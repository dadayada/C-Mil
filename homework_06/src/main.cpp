#include "ballistics.hpp"

#include <iostream>
#include <fstream>
#include <cstring>

using namespace std;

int readInput(const char *path, float scenario[N_SCENARIO], float ammo[N_AMMO])
{
  const int AMMO_COUNT = 5;

  const char *names[AMMO_COUNT] = {"VOG-17", "M67", "RKG-3", "GLIDING-VOG", "GLIDING-RKG"};

  float mass[AMMO_COUNT] = {0.35, 0.6, 1.2, 0.45, 1.4};
  float drag[AMMO_COUNT] = {0.07, 0.1, 0.1, 0.1, 0.1};
  float lift[AMMO_COUNT] = {0.0, 0.0, 0.0, 1.0, 1.0};

  char ammo_name[64] = {};

  ifstream file(path);

  if (!file) {
    cout << "Error: Unable to open the file." << endl;
    return 1;
  }

  if (!(file >> scenario[XD] >> scenario[YD] >> scenario[ZD] >> scenario[TX] >> scenario[TY] >> scenario[ATTACK_SPEED] >>
        scenario[ACCELERATION_PATH] >> ammo_name)) {
    cout << "Error: Failed to read all input values." << endl;
    return 1;
  }

  file.close();

  bool foundAmmoName = false;
  for (int i = 0; i < AMMO_COUNT; ++i) {
    if (strcmp(ammo_name, names[i]) == 0) {
      ammo[M] = mass[i];
      ammo[D] = drag[i];
      ammo[L] = lift[i];
      foundAmmoName = true;
      break;
    }
  }
  if (!foundAmmoName) {
    cout << "Error: Unknown ammo type." << endl;
    return 1;
  }

  return 0;
}

int writeOutput(bool needNewStart, const float scenario[N_SCENARIO], float fireX, float fireY)
{
  ofstream out("./output.txt");
  if (!out) {
    cout << "Error: Unable to open output file." << endl;
    return 1;
  }

  if (needNewStart) {
    out << scenario[XD] << " " << scenario[YD] << " ";
  }
  out << fireX << " " << fireY;

  out.close();

  return 0;
}

int main(int argc, char **argv)
{
  const char *path = (argc > 1) ? argv[1] : "./input.txt";

  float scenario[N_SCENARIO];
  float ammo[N_AMMO];

  int err = readInput(path, scenario, ammo);
  if (err != 0)
    return err;

  bool needNewStart;
  float fireX, fireY;
  err = calcFireSolution(scenario, ammo, needNewStart, fireX, fireY);
  if (err != 0)
    return err;

  return writeOutput(needNewStart, scenario, fireX, fireY);
}
