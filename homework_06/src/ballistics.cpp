#include "ballistics.hpp"

#include <cmath>
#include <iostream>

using namespace std;

int calcProjectileDistance(const float scenario[N_SCENARIO], const float ammo[N_AMMO], float &projectileDistance)
{
  const float g = 9.81;

  float speed = scenario[ATTACK_SPEED];
  float zd = scenario[ZD];
  float m = ammo[M], d = ammo[D], l = ammo[L];

  float a = d * g * m - 2 * pow(d, 2) * l * speed;
  float b = -3 * g * pow(m, 2) + 3 * d * l * m * speed;
  float c = 6 * pow(m, 2) * zd;

  if (a == 0) {
    cout << "Error: model is not applicable." << endl;
    return 1;
  }

  float p = -pow(b, 2) / (3 * pow(a, 2));
  float q = 2 * pow(b, 3) / (27 * pow(a, 3)) + c / a;

  if (p >= 0) {
    cout << "Error: model is not applicable." << endl;
    return 1;
  }

  float arg = (3 * q / (2 * p)) * sqrt(-3 / p);

  if (arg < -1 || arg > 1) {
    cout << "Error: model is not applicable." << endl;
    return 1;
  }

  float fi = acos(arg);

  float t = 2 * sqrt(-p / 3.0) * cos((fi + 4 * M_PI) / 3.0) - b / (3 * a);

  if (t < 0) {
    cout << "Error: model is not applicable." << endl;
    return 1;
  }

  projectileDistance = speed * t - pow(t, 2) * d * speed / (2 * m) +
                       pow(t, 3) * (6 * d * g * l * m - 6 * pow(d, 2) * (pow(l, 2) - 1) * speed) / (36 * pow(m, 2)) +
                       pow(t, 4) *
                         (-6 * pow(d, 2) * g * l * m * (pow(l, 4) + pow(l, 2) + 1) + 3 * pow(d, 3) * pow(l, 2) * (1 + pow(l, 2)) * speed +
                          6 * pow(d, 3) * pow(l, 4) * (1 + pow(l, 2)) * speed) /
                         (36 * pow(1 + pow(l, 2), 2) * pow(m, 3)) +
                       pow(t, 5) * (3 * pow(d, 3) * g * pow(l, 3) * m - 3 * pow(d, 4) * pow(l, 2) * (1 + pow(l, 2)) * speed) /
                         (36 * (1 + pow(l, 2)) * pow(m, 4));

  return 0;
}

void calcFirePoint(float projectileDistance, float scenario[N_SCENARIO], bool &needNewStart, float &fireX, float &fireY)
{
  float distanceToTarget = sqrt(pow(scenario[TX] - scenario[XD], 2) + pow(scenario[TY] - scenario[YD], 2));

  needNewStart = (projectileDistance + scenario[ACCELERATION_PATH]) > distanceToTarget;

  if (needNewStart) {
    if (distanceToTarget == 0) {
      // could be any direction
      scenario[XD] = scenario[TX] - (projectileDistance + scenario[ACCELERATION_PATH]);
    }
    else {
      scenario[XD] = scenario[TX] - (scenario[TX] - scenario[XD]) * (projectileDistance + scenario[ACCELERATION_PATH]) / distanceToTarget;
      scenario[YD] = scenario[TY] - (scenario[TY] - scenario[YD]) * (projectileDistance + scenario[ACCELERATION_PATH]) / distanceToTarget;
    }
    distanceToTarget = sqrt(pow(scenario[TX] - scenario[XD], 2) + pow(scenario[TY] - scenario[YD], 2));
  }

  float ratio = (distanceToTarget - projectileDistance) / distanceToTarget;
  fireX = scenario[XD] + (scenario[TX] - scenario[XD]) * ratio;
  fireY = scenario[YD] + (scenario[TY] - scenario[YD]) * ratio;
}

int calcFireSolution(float scenario[N_SCENARIO], const float ammo[N_AMMO], bool &needNewStart, float &fireX, float &fireY)
{
  float projectileDistance;
  int err = calcProjectileDistance(scenario, ammo, projectileDistance);
  if (err != 0)
    return err;

  calcFirePoint(projectileDistance, scenario, needNewStart, fireX, fireY);
  return 0;
}
