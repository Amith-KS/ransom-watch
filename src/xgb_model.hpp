#pragma once
#include <cmath>

namespace xgb_model {

inline double Tree0(const float f[10]) {
    if (f[7] < 7.95599985f) {
        return -0.19989036;
    } else {
        return 0.19988897;
    }
}

inline double Tree1(const float f[10]) {
    if (f[7] < 7.95599985f) {
        return -0.18178180;
    } else {
        return 0.18178301;
    }
}

inline double Tree2(const float f[10]) {
    if (f[7] < 7.95599985f) {
        return -0.16817628;
    } else {
        return 0.16817722;
    }
}

inline double Tree3(const float f[10]) {
    if (f[7] < 7.95599985f) {
        return -0.15761085;
    } else {
        return 0.15761119;
    }
}

inline double Tree4(const float f[10]) {
    if (f[7] < 7.95599985f) {
        return -0.14919727;
    } else {
        return 0.14919750;
    }
}

inline double Tree5(const float f[10]) {
    if (f[7] < 7.95599985f) {
        return -0.14236443;
    } else {
        return 0.14236441;
    }
}

inline double Tree6(const float f[10]) {
    if (f[7] < 7.95599985f) {
        return -0.13672842;
    } else {
        return 0.13672732;
    }
}

inline double Tree7(const float f[10]) {
    if (f[7] < 7.95599985f) {
        return -0.13201974;
    } else {
        return 0.13202067;
    }
}

inline double Tree8(const float f[10]) {
    if (f[7] < 7.95599985f) {
        return -0.12804323;
    } else {
        return 0.12804104;
    }
}

inline double Tree9(const float f[10]) {
    if (f[7] < 7.95599985f) {
        return -0.12465520;
    } else {
        return 0.12465516;
    }
}

inline double Tree10(const float f[10]) {
    if (f[7] < 7.95599985f) {
        return -0.12174703;
    } else {
        return 0.12174828;
    }
}

inline double Tree11(const float f[10]) {
    if (f[7] < 7.95599985f) {
        return -0.11923486;
    } else {
        return 0.11923724;
    }
}

inline double Tree12(const float f[10]) {
    if (f[7] < 7.95599985f) {
        return -0.11705186;
    } else {
        return 0.11705291;
    }
}

inline double Tree13(const float f[10]) {
    if (f[7] < 7.95599985f) {
        return -0.11514423;
    } else {
        return 0.11514486;
    }
}

inline double Tree14(const float f[10]) {
    if (f[7] < 7.95599985f) {
        return -0.11347362;
    } else {
        return 0.11347156;
    }
}

inline double Tree15(const float f[10]) {
    if (f[7] < 7.95599985f) {
        return -0.11199932;
    } else {
        return 0.11200048;
    }
}

inline double Tree16(const float f[10]) {
    if (f[7] < 7.95599985f) {
        return -0.11069950;
    } else {
        return 0.11069801;
    }
}

inline double Tree17(const float f[10]) {
    if (f[7] < 7.95599985f) {
        return -0.10954539;
    } else {
        return 0.10954056;
    }
}

inline double Tree18(const float f[10]) {
    if (f[7] < 7.95599985f) {
        return -0.10852154;
    } else {
        return 0.10852201;
    }
}

inline double Tree19(const float f[10]) {
    if (f[7] < 7.95599985f) {
        return -0.10760553;
    } else {
        return 0.10760548;
    }
}

inline double Tree20(const float f[10]) {
    if (f[6] < 3.0f) {
        if (f[8] < 0.333000004f) {
            return -0.10644270;
        } else {
            if (f[8] < 0.333999991f) {
                return 0.05818993;
            } else {
                return -0.07710015;
            }
        }
    } else {
        if (f[4] < 8.0f) {
            if (f[2] < 1.0f) {
                return -0.02231425;
            } else {
                return 0.05480019;
            }
        } else {
            return 0.10678718;
        }
    }
}

inline double Tree21(const float f[10]) {
    if (f[7] < 7.95599985f) {
        return -0.10606060;
    } else {
        return 0.10605995;
    }
}

inline double Tree22(const float f[10]) {
    if (f[7] < 7.95599985f) {
        return -0.10540015;
    } else {
        return 0.10539672;
    }
}

inline double Tree23(const float f[10]) {
    if (f[7] < 7.95599985f) {
        return -0.10480368;
    } else {
        return 0.10479919;
    }
}

inline double Tree24(const float f[10]) {
    if (f[7] < 7.95599985f) {
        return -0.10426900;
    } else {
        return 0.10426622;
    }
}

inline double Tree25(const float f[10]) {
    if (f[6] < 3.0f) {
        if (f[8] < 0.333000004f) {
            return -0.10357484;
        } else {
            if (f[6] < 1.0f) {
                return -0.06309525;
            } else {
                return 0.03806841;
            }
        }
    } else {
        if (f[4] < 8.0f) {
            return 0.01873657;
        } else {
            return 0.10377213;
        }
    }
}

inline double Tree26(const float f[10]) {
    if (f[7] < 7.95599985f) {
        return -0.10333314;
    } else {
        return 0.10333705;
    }
}

inline double Tree27(const float f[10]) {
    if (f[7] < 7.95599985f) {
        return -0.10293484;
    } else {
        return 0.10292610;
    }
}

inline double Tree28(const float f[10]) {
    if (f[7] < 7.95599985f) {
        return -0.10255615;
    } else {
        return 0.10255762;
    }
}

inline double Tree29(const float f[10]) {
    if (f[7] < 7.95599985f) {
        return -0.10220747;
    } else {
        return 0.10218846;
    }
}

inline double Tree30(const float f[10]) {
    if (f[7] < 7.95599985f) {
        return -0.10189189;
    } else {
        return 0.10189526;
    }
}

inline double Tree31(const float f[10]) {
    if (f[7] < 7.95599985f) {
        return -0.10159372;
    } else {
        return 0.10160227;
    }
}

inline double Tree32(const float f[10]) {
    if (f[7] < 7.95599985f) {
        return -0.10130797;
    } else {
        return 0.10130670;
    }
}

inline double Tree33(const float f[10]) {
    if (f[7] < 7.95599985f) {
        return -0.10104942;
    } else {
        return 0.10105749;
    }
}

inline double Tree34(const float f[10]) {
    if (f[7] < 7.95599985f) {
        return -0.10079416;
    } else {
        return 0.10079639;
    }
}

inline double Tree35(const float f[10]) {
    if (f[7] < 7.95599985f) {
        return -0.10054969;
    } else {
        return 0.10054707;
    }
}

inline double Tree36(const float f[10]) {
    if (f[7] < 7.95599985f) {
        return -0.10030557;
    } else {
        return 0.10030996;
    }
}

inline double Tree37(const float f[10]) {
    if (f[7] < 7.95599985f) {
        return -0.10006900;
    } else {
        return 0.10007753;
    }
}

inline double Tree38(const float f[10]) {
    if (f[7] < 7.95599985f) {
        return -0.09984969;
    } else {
        return 0.09984468;
    }
}

inline double Tree39(const float f[10]) {
    if (f[7] < 7.95599985f) {
        return -0.09962004;
    } else {
        return 0.09958424;
    }
}

inline double PredictProbability(const float f[10]) {
    double margin = 0.0;
    margin += Tree0(f);
    margin += Tree1(f);
    margin += Tree2(f);
    margin += Tree3(f);
    margin += Tree4(f);
    margin += Tree5(f);
    margin += Tree6(f);
    margin += Tree7(f);
    margin += Tree8(f);
    margin += Tree9(f);
    margin += Tree10(f);
    margin += Tree11(f);
    margin += Tree12(f);
    margin += Tree13(f);
    margin += Tree14(f);
    margin += Tree15(f);
    margin += Tree16(f);
    margin += Tree17(f);
    margin += Tree18(f);
    margin += Tree19(f);
    margin += Tree20(f);
    margin += Tree21(f);
    margin += Tree22(f);
    margin += Tree23(f);
    margin += Tree24(f);
    margin += Tree25(f);
    margin += Tree26(f);
    margin += Tree27(f);
    margin += Tree28(f);
    margin += Tree29(f);
    margin += Tree30(f);
    margin += Tree31(f);
    margin += Tree32(f);
    margin += Tree33(f);
    margin += Tree34(f);
    margin += Tree35(f);
    margin += Tree36(f);
    margin += Tree37(f);
    margin += Tree38(f);
    margin += Tree39(f);
    return 1.0 / (1.0 + std::exp(-margin));
}

} // namespace xgb_model
