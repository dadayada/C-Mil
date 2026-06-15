#include "ballistics.hpp"

#include <gtest/gtest.h>

TEST(CalcFireSolution, Bazovyi1ReferenceOutput)
{
  float scenario[N_SCENARIO] = {};
  scenario[XD] = 180;
  scenario[YD] = 180;
  scenario[ZD] = 100;
  scenario[TX] = 200;
  scenario[TY] = 200;
  scenario[ATTACK_SPEED] = 10;
  scenario[ACCELERATION_PATH] = 10;

  float ammo[N_AMMO] = {0.35f, 0.07f, 0.0f};

  bool needNewStart = false;
  float fireX = 0, fireY = 0;
  int rc = calcFireSolution(scenario, ammo, needNewStart, fireX, fireY);

  EXPECT_EQ(rc, 0);
  EXPECT_TRUE(needNewStart);
  EXPECT_NEAR(scenario[XD], 166.688f, 1e-2);
  EXPECT_NEAR(scenario[YD], 166.688f, 1e-2);
  EXPECT_NEAR(fireX, 173.759f, 1e-2);
  EXPECT_NEAR(fireY, 173.759f, 1e-2);
}

TEST(CalcFireSolution, Bazovyi2NoNewStartNeeded)
{
  float scenario[N_SCENARIO] = {};
  scenario[XD] = 0;
  scenario[YD] = 0;
  scenario[ZD] = 100;
  scenario[TX] = 300;
  scenario[TY] = 300;
  scenario[ATTACK_SPEED] = 20;
  scenario[ACCELERATION_PATH] = 50;

  float ammo[N_AMMO] = {0.45f, 0.1f, 1.0f};

  bool needNewStart = true;
  float fireX = 0, fireY = 0;
  int rc = calcFireSolution(scenario, ammo, needNewStart, fireX, fireY);

  EXPECT_EQ(rc, 0);
  EXPECT_FALSE(needNewStart);
  EXPECT_FLOAT_EQ(scenario[XD], 0.0f);
  EXPECT_FLOAT_EQ(scenario[YD], 0.0f);
  EXPECT_NEAR(fireX, 242.711f, 1e-2);
  EXPECT_NEAR(fireY, 242.711f, 1e-2);
}

TEST(CalcFireSolution, NegativeAltitudeReturnsError)
{
  float scenario[N_SCENARIO] = {};
  scenario[XD] = 180;
  scenario[YD] = 180;
  scenario[ZD] = -100;
  scenario[TX] = 200;
  scenario[TY] = 200;
  scenario[ATTACK_SPEED] = 10;
  scenario[ACCELERATION_PATH] = 10;

  float ammo[N_AMMO] = {0.35f, 0.07f, 0.0f};

  bool needNewStart = false;
  float fireX = 0, fireY = 0;
  int rc = calcFireSolution(scenario, ammo, needNewStart, fireX, fireY);

  EXPECT_NE(rc, 0);
}

TEST(CalcFireSolution, ZeroDistanceToTarget)
{
  float scenario[N_SCENARIO] = {};
  scenario[XD] = 543;
  scenario[YD] = 232;
  scenario[ZD] = 120;
  scenario[TX] = 543;
  scenario[TY] = 232;
  scenario[ATTACK_SPEED] = 13;
  scenario[ACCELERATION_PATH] = 12;

  float ammo[N_AMMO] = {0.6f, 0.1f, 0.0f};

  bool needNewStart = false;
  float fireX = 0, fireY = 0;
  int rc = calcFireSolution(scenario, ammo, needNewStart, fireX, fireY);

  EXPECT_EQ(rc, 0);
  EXPECT_TRUE(needNewStart);
  EXPECT_NEAR(scenario[XD], 478.496f, 1e-2);
  EXPECT_FLOAT_EQ(scenario[YD], 232.0f);
  EXPECT_NEAR(fireX, 490.496f, 1e-2);
  EXPECT_FLOAT_EQ(fireY, 232.0f);
}

TEST(CalcFireSolution, NotApplicableAmmoReturnsError)
{
  float scenario[N_SCENARIO] = {};
  scenario[ZD] = 100;
  scenario[ATTACK_SPEED] = 10;

  float ammo[N_AMMO] = {0.5f, 0.0f, 0.0f};

  bool needNewStart = false;
  float fireX = 0, fireY = 0;
  int rc = calcFireSolution(scenario, ammo, needNewStart, fireX, fireY);

  EXPECT_NE(rc, 0);
}
