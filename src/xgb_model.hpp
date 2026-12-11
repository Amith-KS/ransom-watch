#pragma once
#include <cmath>

namespace xgb_model {

inline constexpr int kFeatureCount = 14;

inline double Tree0(const float f[14]) {
    if (f[12] < 1.66666663f) {
        if (f[10] < 0.333333343f) {
            return -0.15438128;
        } else {
            return 0.15879807;
        }
    } else {
        return -0.15951091;
    }
}

inline double Tree1(const float f[14]) {
    if (f[11] < 0.481481493f) {
        if (f[7] < 7.95599985f) {
            return -0.14782558;
        } else {
            return 0.14078994;
        }
    } else {
        if (f[11] < 0.514285743f) {
            if (f[12] < 1.66666663f) {
                return 0.14749519;
            } else {
                return -0.09411666;
            }
        } else {
            if (f[7] < 7.95599985f) {
                return -0.14363438;
            } else {
                return 0.13166121;
            }
        }
    }
}

inline double Tree2(const float f[14]) {
    if (f[13] < 10.0f) {
        if (f[7] < 7.95599985f) {
            return -0.13851690;
        } else {
            return 0.11772307;
        }
    } else {
        if (f[10] < 0.0186915882f) {
            return -0.13507138;
        } else {
            return 0.13852420;
        }
    }
}

inline double Tree3(const float f[14]) {
    if (f[6] < 3.0f) {
        if (f[8] < 0.333000004f) {
            return -0.13044810;
        } else {
            if (f[6] < 1.0f) {
                return -0.08281594;
            } else {
                return 0.08396776;
            }
        }
    } else {
        if (f[4] < 7.0f) {
            return 0.01357299;
        } else {
            return 0.13087453;
        }
    }
}

inline double Tree4(const float f[14]) {
    if (f[4] < 43.0f) {
        if (f[8] < 0.333000004f) {
            if (f[3] < 19.0f) {
                if (f[13] < 7.0f) {
                    return -0.12398504;
                } else {
                    return 0.03798555;
                }
            } else {
                return 0.00000000;
            }
        } else {
            if (f[13] < 2.5333333f) {
                if (f[2] < 2.0f) {
                    return 0.02072550;
                } else {
                    return -0.06898914;
                }
            } else {
                return 0.11761659;
            }
        }
    } else {
        if (f[11] < 0.473684222f) {
            if (f[5] < 9.0f) {
                if (f[9] < 1506.94995f) {
                    return -0.11762746;
                } else {
                    return 0.00867852;
                }
            } else {
                return -0.11913601;
            }
        } else {
            if (f[13] < 17.5f) {
                return -0.09578875;
            } else {
                return 0.12449153;
            }
        }
    }
}

inline double Tree5(const float f[14]) {
    if (f[12] < 1.66666663f) {
        if (f[11] < 0.357798159f) {
            if (f[1] < 166.0f) {
                if (f[10] < 0.0186915882f) {
                    return -0.10550159;
                } else {
                    return 0.10506919;
                }
            } else {
                if (f[10] < 0.0186915882f) {
                    return -0.11193760;
                } else {
                    return 0.07822812;
                }
            }
        } else {
            if (f[7] < 7.55299997f) {
                return -0.09932259;
            } else {
                return 0.11946494;
            }
        }
    } else {
        return -0.11956281;
    }
}

inline double Tree6(const float f[14]) {
    if (f[11] < 0.478260875f) {
        if (f[5] < 9.0f) {
            if (f[7] < 7.94799995f) {
                return -0.11502337;
            } else {
                return 0.11255639;
            }
        } else {
            return -0.11465702;
        }
    } else {
        if (f[7] < 7.95599985f) {
            return -0.11236952;
        } else {
            return 0.11496531;
        }
    }
}

inline double Tree7(const float f[14]) {
    if (f[10] < 0.333333343f) {
        return -0.11136206;
    } else {
        if (f[13] < 5.05000019f) {
            if (f[10] < 0.75f) {
                return 0.05011487;
            } else {
                return 0.00000000;
            }
        } else {
            return 0.11116887;
        }
    }
}

inline double Tree8(const float f[14]) {
    if (f[12] < 1.66666663f) {
        if (f[12] < 1.375f) {
            if (f[10] < 0.333333343f) {
                return -0.10493664;
            } else {
                if (f[4] < 7.0f) {
                    return 0.02525928;
                } else {
                    return 0.10710254;
                }
            }
        } else {
            if (f[13] < 2.909091f) {
                return 0.00716533;
            } else {
                return 0.10761648;
            }
        }
    } else {
        return -0.10787958;
    }
}

inline double Tree9(const float f[14]) {
    if (f[7] < 7.95599985f) {
        return -0.10522714;
    } else {
        return 0.10519844;
    }
}

inline double Tree10(const float f[14]) {
    if (f[6] < 3.0f) {
        if (f[7] < 7.95599985f) {
            return -0.10260108;
        } else {
            return 0.07780157;
        }
    } else {
        if (f[7] < 7.96000004f) {
            return 0.01596100;
        } else {
            return 0.10250933;
        }
    }
}

inline double Tree11(const float f[14]) {
    if (f[12] < 1.66666663f) {
        if (f[11] < 0.307692319f) {
            if (f[4] < 186.0f) {
                if (f[0] < 5.0f) {
                    return -0.06524289;
                } else {
                    return 0.03959532;
                }
            } else {
                return -0.07722501;
            }
        } else {
            if (f[0] < 9.0f) {
                if (f[8] < 0.333000004f) {
                    return -0.05114120;
                } else {
                    return 0.07611551;
                }
            } else {
                return 0.09998939;
            }
        }
    } else {
        return -0.10018061;
    }
}

inline double Tree12(const float f[14]) {
    if (f[13] < 10.0f) {
        if (f[12] < 1.66666663f) {
            if (f[13] < 2.909091f) {
                return -0.05984378;
            } else {
                if (f[12] < 0.486486495f) {
                    return -0.01123605;
                } else {
                    return 0.04310827;
                }
            }
        } else {
            return -0.09806245;
        }
    } else {
        if (f[11] < 0.0588235296f) {
            if (f[13] < 27.166666f) {
                if (f[12] < 1.038674f) {
                    return 0.05715052;
                } else {
                    return -0.06434397;
                }
            } else {
                return -0.09476014;
            }
        } else {
            if (f[13] < 17.5f) {
                if (f[11] < 0.501319289f) {
                    return 0.07020044;
                } else {
                    return -0.00419713;
                }
            } else {
                return 0.09809590;
            }
        }
    }
}

inline double Tree13(const float f[14]) {
    if (f[12] < 1.66666663f) {
        if (f[7] < 7.921f) {
            return -0.09600851;
        } else {
            return 0.09683082;
        }
    } else {
        return -0.09641802;
    }
}

inline double Tree14(const float f[14]) {
    if (f[8] < 0.333000004f) {
        if (f[7] < 7.95599985f) {
            return -0.09519029;
        } else {
            return 0.09442111;
        }
    } else {
        if (f[7] < 7.55299997f) {
            return -0.05977142;
        } else {
            return 0.09478547;
        }
    }
}

inline double Tree15(const float f[14]) {
    if (f[13] < 7.0f) {
        if (f[12] < 1.66666663f) {
            if (f[5] < 2.0f) {
                if (f[11] < 0.0588235296f) {
                    return -0.03284207;
                } else {
                    return 0.05216850;
                }
            } else {
                return -0.07227123;
            }
        } else {
            return -0.09330805;
        }
    } else {
        if (f[11] < 0.428571433f) {
            if (f[12] < 1.038674f) {
                if (f[13] < 27.166666f) {
                    return 0.05111106;
                } else {
                    return -0.08158551;
                }
            } else {
                return -0.08712266;
            }
        } else {
            if (f[11] < 0.514285743f) {
                return 0.09320346;
            } else {
                if (f[5] < 8.0f) {
                    return 0.06661518;
                } else {
                    return -0.00566176;
                }
            }
        }
    }
}

inline double Tree16(const float f[14]) {
    if (f[10] < 0.333333343f) {
        return -0.09248547;
    } else {
        return 0.09155580;
    }
}

inline double Tree17(const float f[14]) {
    if (f[0] < 576.0f) {
        if (f[10] < 0.333333343f) {
            return -0.09057377;
        } else {
            if (f[9] < 61.0299988f) {
                return -0.01096628;
            } else {
                return 0.09120554;
            }
        }
    } else {
        return -0.09077495;
    }
}

inline double Tree18(const float f[14]) {
    if (f[7] < 7.95599985f) {
        return -0.09044627;
    } else {
        return 0.09031496;
    }
}

inline double Tree19(const float f[14]) {
    if (f[6] < 3.0f) {
        return -0.08731525;
    } else {
        return 0.08847714;
    }
}

inline double Tree20(const float f[14]) {
    if (f[7] < 7.95599985f) {
        return -0.08862986;
    } else {
        return 0.08847001;
    }
}

inline double Tree21(const float f[14]) {
    if (f[12] < 1.66666663f) {
        if (f[11] < 0.357798159f) {
            if (f[1] < 191.0f) {
                if (f[12] < 0.501240671f) {
                    return -0.04215270;
                } else {
                    return 0.01585305;
                }
            } else {
                return -0.05678960;
            }
        } else {
            if (f[11] < 0.514285743f) {
                return 0.08686047;
            } else {
                if (f[8] < 5.0f) {
                    return -0.05706341;
                } else {
                    return 0.06257145;
                }
            }
        }
    } else {
        return -0.08732735;
    }
}

inline double Tree22(const float f[14]) {
    if (f[8] < 0.333000004f) {
        if (f[6] < 7.0f) {
            return -0.08538942;
        } else {
            return 0.08436230;
        }
    } else {
        if (f[2] < 3.0f) {
            return 0.02177682;
        } else {
            return 0.08566783;
        }
    }
}

inline double Tree23(const float f[14]) {
    if (f[7] < 7.95599985f) {
        return -0.08648444;
    } else {
        return 0.08640896;
    }
}

inline double Tree24(const float f[14]) {
    if (f[6] < 3.0f) {
        if (f[10] < 0.333333343f) {
            return -0.08560831;
        } else {
            return 0.04014440;
        }
    } else {
        if (f[9] < 80.1299973f) {
            return 0.01713263;
        } else {
            return 0.08551291;
        }
    }
}

inline double Tree25(const float f[14]) {
    if (f[6] < 3.0f) {
        if (f[0] < 7.0f) {
            if (f[6] < 1.0f) {
                return -0.06744146;
            } else {
                return 0.03450468;
            }
        } else {
            return -0.08486798;
        }
    } else {
        if (f[4] < 8.0f) {
            return 0.00000000;
        } else {
            return 0.08490198;
        }
    }
}

inline double Tree26(const float f[14]) {
    if (f[13] < 7.0f) {
        if (f[12] < 1.66666663f) {
            if (f[5] < 2.0f) {
                if (f[2] < 1.0f) {
                    return -0.00407895;
                } else {
                    return 0.03550341;
                }
            } else {
                return -0.05128456;
            }
        } else {
            return -0.08407514;
        }
    } else {
        if (f[1] < 191.0f) {
            if (f[12] < 1.66666663f) {
                if (f[12] < 0.148148149f) {
                    return 0.01960207;
                } else {
                    return 0.08055984;
                }
            } else {
                return -0.05806772;
            }
        } else {
            if (f[1] < 204.0f) {
                return -0.00061470;
            } else {
                return -0.06660216;
            }
        }
    }
}

inline double Tree27(const float f[14]) {
    if (f[10] < 0.333333343f) {
        return -0.08402686;
    } else {
        if (f[7] < 7.95699978f) {
            return -0.03667446;
        } else {
            return 0.08410730;
        }
    }
}

inline double Tree28(const float f[14]) {
    if (f[7] < 7.95599985f) {
        return -0.08378051;
    } else {
        return 0.08366980;
    }
}

inline double Tree29(const float f[14]) {
    if (f[10] < 0.333333343f) {
        return -0.08306811;
    } else {
        if (f[7] < 7.95900011f) {
            return -0.02117850;
        } else {
            return 0.08303650;
        }
    }
}

inline double Tree30(const float f[14]) {
    if (f[6] < 3.0f) {
        if (f[10] < 0.333333343f) {
            return -0.08262962;
        } else {
            return 0.03639044;
        }
    } else {
        if (f[13] < 10.0f) {
            return 0.00411983;
        } else {
            return 0.08249000;
        }
    }
}

inline double Tree31(const float f[14]) {
    if (f[10] < 0.333333343f) {
        return -0.08222780;
    } else {
        if (f[4] < 8.0f) {
            return 0.02466454;
        } else {
            return 0.08211122;
        }
    }
}

inline double Tree32(const float f[14]) {
    if (f[10] < 0.400000006f) {
        return -0.08183779;
    } else {
        if (f[9] < 78.6699982f) {
            return -0.02680316;
        } else {
            return 0.08178911;
        }
    }
}

inline double Tree33(const float f[14]) {
    if (f[6] < 3.0f) {
        return -0.07749998;
    } else {
        if (f[4] < 9.0f) {
            return 0.00000000;
        } else {
            return 0.08131087;
        }
    }
}

inline double Tree34(const float f[14]) {
    if (f[10] < 0.333333343f) {
        return -0.08106618;
    } else {
        if (f[11] < 0.0588235296f) {
            if (f[4] < 9.0f) {
                return -0.02802840;
            } else {
                return 0.05663450;
            }
        } else {
            return 0.08089648;
        }
    }
}

inline double Tree35(const float f[14]) {
    if (f[6] < 3.0f) {
        if (f[7] < 7.95599985f) {
            return -0.08084962;
        } else {
            return 0.04130182;
        }
    } else {
        if (f[4] < 9.0f) {
            return 0.00000000;
        } else {
            return 0.08057950;
        }
    }
}

inline double Tree36(const float f[14]) {
    if (f[10] < 0.333333343f) {
        return -0.08037984;
    } else {
        if (f[4] < 8.0f) {
            return 0.02061083;
        } else {
            return 0.08028348;
        }
    }
}

inline double Tree37(const float f[14]) {
    if (f[8] < 0.333000004f) {
        if (f[13] < 48.0f) {
            if (f[6] < 8.0f) {
                return -0.07737966;
            } else {
                return 0.05767901;
            }
        } else {
            return 0.05699824;
        }
    } else {
        if (f[6] < 3.0f) {
            return 0.01265094;
        } else {
            return 0.07916743;
        }
    }
}

inline double Tree38(const float f[14]) {
    if (f[10] < 0.333333343f) {
        return -0.07970867;
    } else {
        if (f[7] < 7.95900011f) {
            return -0.01424633;
        } else {
            return 0.08003715;
        }
    }
}

inline double Tree39(const float f[14]) {
    if (f[7] < 7.95599985f) {
        return -0.07991882;
    } else {
        return 0.07981650;
    }
}

inline double Tree40(const float f[14]) {
    if (f[6] < 3.0f) {
        if (f[0] < 7.0f) {
            if (f[6] < 1.0f) {
                return -0.04581878;
            } else {
                return 0.02394070;
            }
        } else {
            return -0.07887693;
        }
    } else {
        if (f[6] < 8.0f) {
            return 0.01224117;
        } else {
            return 0.07883803;
        }
    }
}

inline double Tree41(const float f[14]) {
    if (f[7] < 7.95599985f) {
        return -0.07936272;
    } else {
        return 0.07911871;
    }
}

inline double Tree42(const float f[14]) {
    if (f[6] < 3.0f) {
        if (f[7] < 7.95599985f) {
            return -0.07855234;
        } else {
            return 0.04174419;
        }
    } else {
        if (f[4] < 17.0f) {
            return 0.00745833;
        } else {
            return 0.07819750;
        }
    }
}

inline double Tree43(const float f[14]) {
    if (f[6] < 3.0f) {
        if (f[9] < 108.629997f) {
            if (f[0] < 4.0f) {
                return 0.00484632;
            } else {
                return -0.04529337;
            }
        } else {
            return -0.07716223;
        }
    } else {
        if (f[4] < 14.0f) {
            return 0.00364229;
        } else {
            return 0.07783806;
        }
    }
}

inline double Tree44(const float f[14]) {
    if (f[7] < 7.95599985f) {
        return -0.07834942;
    } else {
        return 0.07817286;
    }
}

inline double Tree45(const float f[14]) {
    if (f[6] < 3.0f) {
        if (f[5] < 2.0f) {
            if (f[7] < 7.921f) {
                return -0.06273336;
            } else {
                return 0.04179517;
            }
        } else {
            return -0.07659218;
        }
    } else {
        if (f[6] < 8.0f) {
            return 0.00630997;
        } else {
            return 0.07702988;
        }
    }
}

inline double Tree46(const float f[14]) {
    if (f[10] < 0.400000006f) {
        return -0.07654803;
    } else {
        if (f[9] < 80.1299973f) {
            return 0.00198773;
        } else {
            return 0.07693318;
        }
    }
}

inline double Tree47(const float f[14]) {
    if (f[10] < 0.333333343f) {
        return -0.07646485;
    } else {
        if (f[9] < 78.6699982f) {
            return -0.00585659;
        } else {
            return 0.07634942;
        }
    }
}

inline double Tree48(const float f[14]) {
    if (f[11] < 0.478260875f) {
        if (f[0] < 198.0f) {
            if (f[6] < 1.0f) {
                return -0.05154626;
            } else {
                if (f[13] < 6.25f) {
                    return -0.00558903;
                } else {
                    return 0.03836342;
                }
            }
        } else {
            return -0.07451528;
        }
    } else {
        if (f[6] < 3.0f) {
            if (f[0] < 9.0f) {
                return 0.00805773;
            } else {
                return -0.04323196;
            }
        } else {
            return 0.07572487;
        }
    }
}

inline double Tree49(const float f[14]) {
    if (f[13] < 10.0f) {
        if (f[9] < 108.629997f) {
            if (f[5] < 2.0f) {
                return 0.00000000;
            } else {
                return -0.03703096;
            }
        } else {
            return -0.07189726;
        }
    } else {
        if (f[5] < 8.0f) {
            if (f[6] < 1.0f) {
                return -0.04533298;
            } else {
                return 0.07528401;
            }
        } else {
            return 0.00525936;
        }
    }
}

inline double Tree50(const float f[14]) {
    if (f[6] < 8.0f) {
        if (f[8] < 0.333000004f) {
            return -0.07124311;
        } else {
            return 0.02698130;
        }
    } else {
        return 0.07503925;
    }
}

inline double Tree51(const float f[14]) {
    if (f[7] < 7.95599985f) {
        return -0.07585171;
    } else {
        return 0.07580332;
    }
}

inline double Tree52(const float f[14]) {
    if (f[10] < 0.333333343f) {
        return -0.07446776;
    } else {
        if (f[13] < 10.0f) {
            return 0.01144524;
        } else {
            return 0.07422444;
        }
    }
}

inline double Tree53(const float f[14]) {
    if (f[8] < 0.333000004f) {
        if (f[4] < 64.0f) {
            if (f[7] < 7.921f) {
                return -0.07370202;
            } else {
                return 0.03508070;
            }
        } else {
            if (f[3] < 32.0f) {
                return -0.02673044;
            } else {
                return 0.04388969;
            }
        }
    } else {
        return 0.06937250;
    }
}

inline double Tree54(const float f[14]) {
    if (f[10] < 0.333333343f) {
        return -0.07358883;
    } else {
        if (f[9] < 80.1299973f) {
            return 0.00000000;
        } else {
            return 0.07320456;
        }
    }
}

inline double Tree55(const float f[14]) {
    if (f[10] < 0.333333343f) {
        return -0.07303803;
    } else {
        if (f[9] < 80.9100037f) {
            return 0.00114006;
        } else {
            return 0.07217424;
        }
    }
}

inline double Tree56(const float f[14]) {
    if (f[10] < 0.333333343f) {
        return -0.07253308;
    } else {
        if (f[13] < 6.25f) {
            return 0.00449474;
        } else {
            return 0.07242530;
        }
    }
}

inline double Tree57(const float f[14]) {
    if (f[6] < 8.0f) {
        if (f[7] < 7.95599985f) {
            return -0.07330564;
        } else {
            return 0.04433175;
        }
    } else {
        return 0.07165530;
    }
}

inline double Tree58(const float f[14]) {
    if (f[10] < 0.333333343f) {
        return -0.07122610;
    } else {
        if (f[13] < 10.0f) {
            return 0.00398333;
        } else {
            return 0.07100100;
        }
    }
}

inline double Tree59(const float f[14]) {
    if (f[7] < 7.95599985f) {
        return -0.07223967;
    } else {
        return 0.07187752;
    }
}

inline double PredictProbability(const float f[14]) {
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
    margin += Tree40(f);
    margin += Tree41(f);
    margin += Tree42(f);
    margin += Tree43(f);
    margin += Tree44(f);
    margin += Tree45(f);
    margin += Tree46(f);
    margin += Tree47(f);
    margin += Tree48(f);
    margin += Tree49(f);
    margin += Tree50(f);
    margin += Tree51(f);
    margin += Tree52(f);
    margin += Tree53(f);
    margin += Tree54(f);
    margin += Tree55(f);
    margin += Tree56(f);
    margin += Tree57(f);
    margin += Tree58(f);
    margin += Tree59(f);
    return 1.0 / (1.0 + std::exp(-margin));
}

} // namespace xgb_model
