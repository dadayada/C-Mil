#pragma once

enum { XD, YD, ZD, TX, TY, ATTACK_SPEED, ACCELERATION_PATH, N_SCENARIO };

enum { M, D, L, N_AMMO };

int calcProjectileDistance(const float scenario[N_SCENARIO], const float ammo[N_AMMO], float &projectileDistance);

void calcFirePoint(float projectileDistance, float scenario[N_SCENARIO], bool &needNewStart, float &fireX, float &fireY);

int calcFireSolution(float scenario[N_SCENARIO], const float ammo[N_AMMO], bool &needNewStart, float &fireX, float &fireY);
