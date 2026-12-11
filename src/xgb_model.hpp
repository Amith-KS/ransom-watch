#pragma once
#include <cmath>

namespace xgb_model {

inline constexpr int kFeatureCount = 14;

inline double Tree0(const float f[14]) {
    if (f[12] < 1.66666663f) {
        if (f[10] < 0.294117659f) {
            return -0.15616438;
        } else {
            if (f[10] < 0.363636374f) {
                return 0.03642579;
            } else {
                if (f[9] < 53.6300011f) {
                    return -0.03203209;
                } else {
                    return 0.15965740;
                }
            }
        }
    } else {
        return -0.15976661;
    }
}

inline double Tree1(const float f[14]) {
    if (f[12] < 1.66666663f) {
        if (f[1] < 204.0f) {
            if (f[13] < 5.91666651f) {
                if (f[1] < 4.0f) {
                    return -0.02061368;
                } else {
                    return -0.12529074;
                }
            } else {
                if (f[1] < 191.0f) {
                    return 0.14426224;
                } else {
                    return 0.03897183;
                }
            }
        } else {
            return -0.13254540;
        }
    } else {
        return -0.14797057;
    }
}

inline double Tree2(const float f[14]) {
    if (f[8] < 0.333000004f) {
        if (f[7] < 7.95699978f) {
            return -0.13907047;
        } else {
            if (f[8] < 0.00100000005f) {
                return 0.13815467;
            } else {
                return -0.10829859;
            }
        }
    } else {
        if (f[13] < 4.66666651f) {
            if (f[3] < 1.0f) {
                if (f[0] < 4.0f) {
                    return 0.09887702;
                } else {
                    return -0.01730517;
                }
            } else {
                return -0.12633304;
            }
        } else {
            return 0.13883480;
        }
    }
}

inline double Tree3(const float f[14]) {
    if (f[6] < 6.0f) {
        if (f[7] < 7.95699978f) {
            return -0.13142942;
        } else {
            if (f[4] < 11.0f) {
                if (f[3] < 2.0f) {
                    return 0.12053923;
                } else {
                    return 0.02069862;
                }
            } else {
                return -0.10589635;
            }
        }
    } else {
        if (f[13] < 7.30000019f) {
            return -0.09562851;
        } else {
            return 0.13121505;
        }
    }
}

inline double Tree4(const float f[14]) {
    if (f[10] < 0.400000006f) {
        return -0.12475498;
    } else {
        if (f[9] < 59.9399986f) {
            return -0.05575890;
        } else {
            if (f[4] < 2.0f) {
                return -0.06902742;
            } else {
                return 0.12491206;
            }
        }
    }
}

inline double Tree5(const float f[14]) {
    if (f[10] < 0.400000006f) {
        return -0.11942128;
    } else {
        if (f[12] < 1.66666663f) {
            if (f[9] < 32.8300018f) {
                return -0.00443179;
            } else {
                return 0.11962473;
            }
        } else {
            return -0.09640500;
        }
    }
}

inline double Tree6(const float f[14]) {
    if (f[2] < 10.0f) {
        if (f[13] < 10.0f) {
            if (f[10] < 0.400000006f) {
                if (f[12] < 0.964285731f) {
                    return -0.07958408;
                } else {
                    return -0.11499412;
                }
            } else {
                if (f[12] < 1.66666663f) {
                    return 0.07960849;
                } else {
                    return -0.09510618;
                }
            }
        } else {
            if (f[10] < 0.0131578948f) {
                return -0.11513296;
            } else {
                return 0.11453605;
            }
        }
    } else {
        if (f[10] < 0.150943398f) {
            return -0.10796572;
        } else {
            return 0.11506852;
        }
    }
}

inline double Tree7(const float f[14]) {
    if (f[11] < 0.476744175f) {
        if (f[0] < 203.0f) {
            if (f[13] < 2.92307687f) {
                return -0.10912526;
            } else {
                if (f[13] < 28.0f) {
                    return 0.06796321;
                } else {
                    return -0.10404631;
                }
            }
        } else {
            return -0.11112456;
        }
    } else {
        if (f[11] < 0.514285743f) {
            if (f[0] < 578.0f) {
                if (f[0] < 3.0f) {
                    return 0.00577865;
                } else {
                    return 0.11005751;
                }
            } else {
                return -0.10317469;
            }
        } else {
            if (f[3] < 1.0f) {
                if (f[13] < 5.125f) {
                    return -0.01396167;
                } else {
                    return 0.10160483;
                }
            } else {
                return -0.11025865;
            }
        }
    }
}

inline double Tree8(const float f[14]) {
    if (f[12] < 1.66666663f) {
        if (f[9] < 59.9399986f) {
            if (f[11] < 1.0f) {
                return -0.10259409;
            } else {
                return -0.00257740;
            }
        } else {
            if (f[11] < 0.402985066f) {
                if (f[10] < 0.263157904f) {
                    return -0.10860680;
                } else {
                    return 0.10310113;
                }
            } else {
                if (f[13] < 3.85714293f) {
                    return -0.02926411;
                } else {
                    return 0.10730323;
                }
            }
        }
    } else {
        return -0.10796350;
    }
}

inline double Tree9(const float f[14]) {
    if (f[7] < 7.95599985f) {
        return -0.10548217;
    } else {
        if (f[7] < 7.97599983f) {
            if (f[12] < 1.66666663f) {
                if (f[9] < 59.9399986f) {
                    return 0.01614904;
                } else {
                    return 0.10545492;
                }
            } else {
                return -0.05885321;
            }
        } else {
            return -0.08902778;
        }
    }
}

inline double Tree10(const float f[14]) {
    if (f[10] < 0.400000006f) {
        if (f[8] < 0.488000005f) {
            return -0.10279758;
        } else {
            if (f[10] < 0.294117659f) {
                return -0.09402380;
            } else {
                return 0.07747738;
            }
        }
    } else {
        if (f[12] < 1.66666663f) {
            if (f[7] < 7.92299986f) {
                return -0.06895823;
            } else {
                return 0.10285743;
            }
        } else {
            return -0.07951535;
        }
    }
}

inline double Tree11(const float f[14]) {
    if (f[7] < 7.95599985f) {
        return -0.10066929;
    } else {
        if (f[7] < 7.97599983f) {
            if (f[13] < 1.75555551f) {
                return 0.00451450;
            } else {
                return 0.10019910;
            }
        } else {
            return -0.08268912;
        }
    }
}

inline double Tree12(const float f[14]) {
    if (f[10] < 0.400000006f) {
        return -0.09818769;
    } else {
        if (f[9] < 59.9399986f) {
            if (f[9] < 40.0f) {
                return -0.06725461;
            } else {
                return -0.00052228;
            }
        } else {
            if (f[4] < 3.0f) {
                if (f[8] < 0.00100000005f) {
                    return -0.03756226;
                } else {
                    return 0.06890437;
                }
            } else {
                return 0.09841319;
            }
        }
    }
}

inline double Tree13(const float f[14]) {
    if (f[7] < 7.95599985f) {
        return -0.09692326;
    } else {
        if (f[7] < 7.97599983f) {
            if (f[12] < 1.66666663f) {
                return 0.09652989;
            } else {
                return -0.05157061;
            }
        } else {
            return -0.07853306;
        }
    }
}

inline double Tree14(const float f[14]) {
    if (f[7] < 7.95599985f) {
        return -0.09530982;
    } else {
        if (f[7] < 7.97599983f) {
            if (f[6] < 6.0f) {
                if (f[1] < 6.0f) {
                    return 0.07104267;
                } else {
                    return -0.03211374;
                }
            } else {
                return 0.09506859;
            }
        } else {
            return -0.07611994;
        }
    }
}

inline double Tree15(const float f[14]) {
    if (f[11] < 0.476744175f) {
        if (f[10] < 0.400000006f) {
            if (f[8] < 0.333999991f) {
                return -0.09371278;
            } else {
                return 0.05656726;
            }
        } else {
            if (f[7] < 7.954f) {
                return -0.07598496;
            } else {
                return 0.08895995;
            }
        }
    } else {
        if (f[7] < 7.95599985f) {
            return -0.09246593;
        } else {
            if (f[5] < 9.0f) {
                if (f[10] < 0.481481493f) {
                    return 0.00000000;
                } else {
                    return 0.09379225;
                }
            } else {
                return -0.07552999;
            }
        }
    }
}

inline double Tree16(const float f[14]) {
    if (f[6] < 6.0f) {
        if (f[10] < 0.400000006f) {
            return -0.09181156;
        } else {
            if (f[7] < 7.954f) {
                return -0.07346928;
            } else {
                return 0.08169013;
            }
        }
    } else {
        if (f[10] < 0.200000003f) {
            return -0.05443050;
        } else {
            return 0.09232260;
        }
    }
}

inline double Tree17(const float f[14]) {
    if (f[10] < 0.400000006f) {
        return -0.09089763;
    } else {
        if (f[7] < 7.954f) {
            return -0.07487185;
        } else {
            return 0.09135400;
        }
    }
}

inline double Tree18(const float f[14]) {
    if (f[10] < 0.400000006f) {
        return -0.08979478;
    } else {
        if (f[13] < 1.35294116f) {
            if (f[0] < 2.0f) {
                return 0.03551576;
            } else {
                return -0.06628808;
            }
        } else {
            return 0.08988770;
        }
    }
}

inline double Tree19(const float f[14]) {
    if (f[12] < 1.66666663f) {
        if (f[6] < 1.0f) {
            return -0.08634513;
        } else {
            if (f[5] < 9.0f) {
                if (f[11] < 0.514285743f) {
                    return 0.08883095;
                } else {
                    return 0.05446062;
                }
            } else {
                return -0.05750289;
            }
        }
    } else {
        return -0.08934692;
    }
}

inline double Tree20(const float f[14]) {
    if (f[8] < 0.333000004f) {
        if (f[6] < 7.0f) {
            return -0.08748794;
        } else {
            if (f[6] < 16.0f) {
                if (f[13] < 10.0f) {
                    return -0.03432373;
                } else {
                    return 0.04998360;
                }
            } else {
                return 0.08726902;
            }
        }
    } else {
        if (f[3] < 1.0f) {
            if (f[13] < 2.07692313f) {
                return 0.02108698;
            } else {
                return 0.08868481;
            }
        } else {
            return -0.07213225;
        }
    }
}

inline double Tree21(const float f[14]) {
    if (f[10] < 0.400000006f) {
        if (f[8] < 0.5f) {
            return -0.08781736;
        } else {
            if (f[8] < 0.528999984f) {
                return 0.02337414;
            } else {
                return -0.07177695;
            }
        }
    } else {
        if (f[13] < 1.35294116f) {
            return -0.02412253;
        } else {
            if (f[4] < 7.0f) {
                if (f[11] < 0.0526315793f) {
                    return -0.01729972;
                } else {
                    return 0.06389912;
                }
            } else {
                return 0.08770779;
            }
        }
    }
}

inline double Tree22(const float f[14]) {
    if (f[6] < 6.0f) {
        if (f[10] < 0.400000006f) {
            if (f[10] < 0.333333343f) {
                return -0.08716465;
            } else {
                if (f[5] < 2.0f) {
                    return 0.07184295;
                } else {
                    return -0.07932666;
                }
            }
        } else {
            if (f[11] < 0.0526315793f) {
                if (f[12] < 1.03488374f) {
                    return 0.00000000;
                } else {
                    return -0.06110041;
                }
            } else {
                return 0.07527139;
            }
        }
    } else {
        if (f[5] < 9.0f) {
            return 0.08684254;
        } else {
            return -0.04394947;
        }
    }
}

inline double Tree23(const float f[14]) {
    if (f[7] < 7.95599985f) {
        return -0.08659068;
    } else {
        return 0.08376621;
    }
}

inline double Tree24(const float f[14]) {
    if (f[6] < 6.0f) {
        if (f[8] < 0.307999998f) {
            if (f[7] < 7.95699978f) {
                return -0.08593185;
            } else {
                if (f[7] < 7.96099997f) {
                    return 0.04814594;
                } else {
                    return -0.00715956;
                }
            }
        } else {
            if (f[3] < 1.0f) {
                return 0.06836163;
            } else {
                return -0.06725108;
            }
        }
    } else {
        if (f[6] < 9.0f) {
            return 0.02774767;
        } else {
            return 0.08529449;
        }
    }
}

inline double Tree25(const float f[14]) {
    if (f[7] < 7.95599985f) {
        return -0.08544429;
    } else {
        if (f[5] < 9.0f) {
            if (f[13] < 2.909091f) {
                if (f[13] < 1.75555551f) {
                    return -0.00593074;
                } else {
                    return 0.01956329;
                }
            } else {
                return 0.08535471;
            }
        } else {
            return -0.06413417;
        }
    }
}

inline double Tree26(const float f[14]) {
    if (f[10] < 0.400000006f) {
        if (f[7] < 7.95900011f) {
            return -0.08481358;
        } else {
            if (f[0] < 9.0f) {
                return 0.03312188;
            } else {
                return -0.06651524;
            }
        }
    } else {
        if (f[6] < 2.0f) {
            if (f[7] < 7.954f) {
                return -0.05239294;
            } else {
                return 0.05181763;
            }
        } else {
            return 0.08403994;
        }
    }
}

inline double Tree27(const float f[14]) {
    if (f[6] < 6.0f) {
        if (f[7] < 7.95599985f) {
            return -0.08443968;
        } else {
            if (f[3] < 2.0f) {
                return 0.06720730;
            } else {
                if (f[13] < 3.69230771f) {
                    return -0.05413896;
                } else {
                    return 0.00436031;
                }
            }
        }
    } else {
        if (f[13] < 10.0f) {
            return -0.03270885;
        } else {
            return 0.08430293;
        }
    }
}

inline double Tree28(const float f[14]) {
    if (f[12] < 1.66666663f) {
        if (f[10] < 0.294117659f) {
            return -0.07869241;
        } else {
            return 0.08307677;
        }
    } else {
        return -0.08391125;
    }
}

inline double Tree29(const float f[14]) {
    if (f[10] < 0.400000006f) {
        if (f[7] < 7.95900011f) {
            return -0.08350575;
        } else {
            if (f[4] < 4.0f) {
                return 0.05354509;
            } else {
                return -0.06344531;
            }
        }
    } else {
        if (f[7] < 7.954f) {
            return -0.06034366;
        } else {
            return 0.08331644;
        }
    }
}

inline double Tree30(const float f[14]) {
    if (f[4] < 78.0f) {
        if (f[6] < 8.0f) {
            if (f[0] < 21.0f) {
                if (f[6] < 1.0f) {
                    return -0.06999177;
                } else {
                    return 0.01679851;
                }
            } else {
                return -0.08306585;
            }
        } else {
            return 0.07445224;
        }
    } else {
        if (f[13] < 17.0f) {
            return -0.05962653;
        } else {
            if (f[1] < 204.0f) {
                if (f[1] < 191.0f) {
                    return 0.07960304;
                } else {
                    return 0.01747326;
                }
            } else {
                return -0.05897738;
            }
        }
    }
}

inline double Tree31(const float f[14]) {
    if (f[10] < 0.400000006f) {
        if (f[10] < 0.333333343f) {
            return -0.08289012;
        } else {
            if (f[2] < 1.0f) {
                return -0.07002657;
            } else {
                return 0.05198313;
            }
        }
    } else {
        if (f[9] < 75.2399979f) {
            if (f[0] < 2.0f) {
                return 0.03287594;
            } else {
                return -0.05111790;
            }
        } else {
            if (f[4] < 4.0f) {
                return 0.00000000;
            } else {
                return 0.08272852;
            }
        }
    }
}

inline double Tree32(const float f[14]) {
    if (f[12] < 1.66666663f) {
        if (f[11] < 0.307692319f) {
            if (f[7] < 7.954f) {
                return -0.07327635;
            } else {
                return 0.07064009;
            }
        } else {
            if (f[7] < 7.89099979f) {
                return -0.05554677;
            } else {
                if (f[9] < 79.1800003f) {
                    return 0.00270594;
                } else {
                    return 0.08133050;
                }
            }
        }
    } else {
        return -0.08250470;
    }
}

inline double Tree33(const float f[14]) {
    if (f[13] < 10.0f) {
        if (f[12] < 1.66666663f) {
            if (f[5] < 2.0f) {
                if (f[7] < 7.92299986f) {
                    return -0.05685306;
                } else {
                    return 0.06619430;
                }
            } else {
                return -0.06640071;
            }
        } else {
            return -0.08214063;
        }
    } else {
        if (f[6] < 1.0f) {
            return -0.07096724;
        } else {
            return 0.08209916;
        }
    }
}

inline double Tree34(const float f[14]) {
    if (f[7] < 7.95599985f) {
        return -0.08204244;
    } else {
        if (f[9] < 75.2399979f) {
            return 0.00296862;
        } else {
            if (f[7] < 7.97599983f) {
                return 0.08166010;
            } else {
                return -0.04893586;
            }
        }
    }
}

inline double Tree35(const float f[14]) {
    if (f[11] < 0.476744175f) {
        if (f[6] < 8.0f) {
            if (f[8] < 0.333999991f) {
                return -0.08073834;
            } else {
                return 0.04874136;
            }
        } else {
            return 0.06047308;
        }
    } else {
        if (f[11] < 0.514285743f) {
            if (f[6] < 3.0f) {
                if (f[0] < 7.0f) {
                    return 0.02809274;
                } else {
                    return -0.05733369;
                }
            } else {
                return 0.08145364;
            }
        } else {
            if (f[2] < 35.0f) {
                if (f[0] < 3.0f) {
                    return 0.00354645;
                } else {
                    return -0.07493341;
                }
            } else {
                return 0.04194298;
            }
        }
    }
}

inline double Tree36(const float f[14]) {
    if (f[7] < 7.95599985f) {
        return -0.08148905;
    } else {
        if (f[5] < 9.0f) {
            if (f[10] < 0.363636374f) {
                return -0.00082534;
            } else {
                return 0.08111112;
            }
        } else {
            return -0.04954418;
        }
    }
}

inline double Tree37(const float f[14]) {
    if (f[8] < 0.333000004f) {
        if (f[3] < 42.0f) {
            if (f[0] < 203.0f) {
                if (f[10] < 0.363636374f) {
                    return -0.07578169;
                } else {
                    return 0.04086421;
                }
            } else {
                return -0.08075993;
            }
        } else {
            if (f[9] < 172.529999f) {
                return 0.07543151;
            } else {
                return 0.01364813;
            }
        }
    } else {
        if (f[10] < 0.294117659f) {
            return -0.05591332;
        } else {
            return 0.08096612;
        }
    }
}

inline double Tree38(const float f[14]) {
    if (f[7] < 7.95599985f) {
        return -0.08101160;
    } else {
        if (f[6] < 16.0f) {
            if (f[10] < 0.294117659f) {
                return -0.05605455;
            } else {
                return 0.06892134;
            }
        } else {
            return 0.08070533;
        }
    }
}

inline double Tree39(const float f[14]) {
    if (f[10] < 0.400000006f) {
        return -0.07852154;
    } else {
        if (f[9] < 75.2399979f) {
            return -0.01387599;
        } else {
            if (f[4] < 5.0f) {
                return 0.00858223;
            } else {
                return 0.08050399;
            }
        }
    }
}

inline double Tree40(const float f[14]) {
    if (f[10] < 0.400000006f) {
        if (f[8] < 0.5f) {
            return -0.08029766;
        } else {
            if (f[10] < 0.189189196f) {
                return -0.04887575;
            } else {
                return 0.03477251;
            }
        }
    } else {
        if (f[4] < 8.0f) {
            if (f[2] < 1.0f) {
                if (f[0] < 6.0f) {
                    return 0.00000000;
                } else {
                    return -0.03103876;
                }
            } else {
                return 0.04041839;
            }
        } else {
            return 0.08010341;
        }
    }
}

inline double Tree41(const float f[14]) {
    if (f[6] < 7.0f) {
        if (f[0] < 21.0f) {
            if (f[8] < 0.289999992f) {
                if (f[11] < 0.433962256f) {
                    return -0.05675481;
                } else {
                    return -0.00442574;
                }
            } else {
                if (f[11] < 0.501319289f) {
                    return 0.04540274;
                } else {
                    return -0.04084151;
                }
            }
        } else {
            return -0.08004003;
        }
    } else {
        if (f[6] < 15.0f) {
            return 0.02554199;
        } else {
            return 0.07982089;
        }
    }
}

inline double Tree42(const float f[14]) {
    if (f[7] < 7.95699978f) {
        return -0.08005752;
    } else {
        if (f[10] < 0.294117659f) {
            return -0.04946574;
        } else {
            return 0.07962089;
        }
    }
}

inline double Tree43(const float f[14]) {
    if (f[7] < 7.95599985f) {
        return -0.07982043;
    } else {
        if (f[10] < 0.294117659f) {
            return -0.04984540;
        } else {
            return 0.07905581;
        }
    }
}

inline double Tree44(const float f[14]) {
    if (f[7] < 7.95599985f) {
        return -0.07959025;
    } else {
        if (f[10] < 0.294117659f) {
            return -0.04808401;
        } else {
            return 0.07898757;
        }
    }
}

inline double Tree45(const float f[14]) {
    if (f[6] < 6.0f) {
        if (f[12] < 1.66666663f) {
            if (f[6] < 1.0f) {
                return -0.05784794;
            } else {
                if (f[11] < 0.501319289f) {
                    return 0.04371766;
                } else {
                    return -0.02406332;
                }
            }
        } else {
            return -0.07908431;
        }
    } else {
        if (f[6] < 15.0f) {
            return 0.01558677;
        } else {
            return 0.07888822;
        }
    }
}

inline double Tree46(const float f[14]) {
    if (f[8] < 0.333000004f) {
        if (f[6] < 16.0f) {
            if (f[12] < 1.66666663f) {
                if (f[12] < 1.05882359f) {
                    return -0.04559149;
                } else {
                    return 0.00000000;
                }
            } else {
                return -0.07893030;
            }
        } else {
            return 0.07213323;
        }
    } else {
        if (f[3] < 1.0f) {
            return 0.07778094;
        } else {
            return -0.04110899;
        }
    }
}

inline double Tree47(const float f[14]) {
    if (f[6] < 6.0f) {
        if (f[7] < 7.95599985f) {
            return -0.07879896;
        } else {
            if (f[4] < 9.0f) {
                return 0.03914194;
            } else {
                return -0.02268951;
            }
        }
    } else {
        if (f[10] < 0.489583343f) {
            return 0.00321809;
        } else {
            return 0.07796362;
        }
    }
}

inline double Tree48(const float f[14]) {
    if (f[12] < 1.66666663f) {
        if (f[6] < 1.0f) {
            return -0.05583893;
        } else {
            if (f[6] < 7.0f) {
                if (f[3] < 1.0f) {
                    return 0.03908833;
                } else {
                    return -0.01840090;
                }
            } else {
                return 0.07802937;
            }
        }
    } else {
        return -0.07844204;
    }
}

inline double Tree49(const float f[14]) {
    if (f[6] < 6.0f) {
        if (f[7] < 7.95599985f) {
            return -0.07828244;
        } else {
            if (f[3] < 2.0f) {
                return 0.02971766;
            } else {
                return -0.02539583;
            }
        }
    } else {
        if (f[13] < 17.0f) {
            return 0.00000000;
        } else {
            return 0.07799808;
        }
    }
}

inline double Tree50(const float f[14]) {
    if (f[4] < 78.0f) {
        if (f[8] < 0.333000004f) {
            if (f[12] < 1.66666663f) {
                if (f[4] < 10.0f) {
                    return -0.00238426;
                } else {
                    return 0.02167595;
                }
            } else {
                return -0.07778559;
            }
        } else {
            if (f[5] < 2.0f) {
                return 0.06068596;
            } else {
                return -0.00570005;
            }
        }
    } else {
        if (f[11] < 0.476190478f) {
            if (f[12] < 1.03488374f) {
                return 0.00000000;
            } else {
                return -0.03880392;
            }
        } else {
            return 0.07490335;
        }
    }
}

inline double Tree51(const float f[14]) {
    if (f[12] < 1.66666663f) {
        if (f[5] < 8.0f) {
            if (f[13] < 2.76923084f) {
                if (f[8] < 0.289999992f) {
                    return -0.01069722;
                } else {
                    return 0.00151932;
                }
            } else {
                if (f[6] < 3.0f) {
                    return -0.00119994;
                } else {
                    return 0.07592812;
                }
            }
        } else {
            if (f[2] < 60.0f) {
                return -0.03072087;
            } else {
                return 0.03780681;
            }
        }
    } else {
        return -0.07769848;
    }
}

inline double Tree52(const float f[14]) {
    if (f[7] < 7.95599985f) {
        return -0.07760683;
    } else {
        if (f[13] < 7.30000019f) {
            if (f[2] < 4.0f) {
                return 0.03731211;
            } else {
                return -0.03854448;
            }
        } else {
            return 0.07719070;
        }
    }
}

inline double Tree53(const float f[14]) {
    if (f[6] < 7.0f) {
        return -0.06676270;
    } else {
        if (f[6] < 16.0f) {
            return 0.01635568;
        } else {
            return 0.07687052;
        }
    }
}

inline double Tree54(const float f[14]) {
    if (f[7] < 7.95599985f) {
        return -0.07702290;
    } else {
        if (f[11] < 0.514285743f) {
            return 0.07468186;
        } else {
            return -0.00410515;
        }
    }
}

inline double Tree55(const float f[14]) {
    if (f[7] < 7.95599985f) {
        return -0.07680129;
    } else {
        if (f[10] < 0.294117659f) {
            return -0.04059123;
        } else {
            return 0.07604197;
        }
    }
}

inline double Tree56(const float f[14]) {
    if (f[10] < 0.400000006f) {
        if (f[0] < 3.0f) {
            return -0.00396760;
        } else {
            return -0.07624803;
        }
    } else {
        if (f[10] < 1.0f) {
            return 0.07454602;
        } else {
            return 0.01135489;
        }
    }
}

inline double Tree57(const float f[14]) {
    if (f[10] < 0.400000006f) {
        if (f[0] < 3.0f) {
            return -0.01083996;
        } else {
            return -0.07583948;
        }
    } else {
        if (f[4] < 7.0f) {
            return 0.00307637;
        } else {
            return 0.07565155;
        }
    }
}

inline double Tree58(const float f[14]) {
    if (f[8] < 0.307999998f) {
        if (f[0] < 324.0f) {
            if (f[12] < 1.66666663f) {
                if (f[6] < 1.0f) {
                    return -0.04122581;
                } else {
                    return 0.05299537;
                }
            } else {
                return -0.06073860;
            }
        } else {
            return -0.07380038;
        }
    } else {
        if (f[6] < 6.0f) {
            return 0.00370635;
        } else {
            return 0.07358449;
        }
    }
}

inline double Tree59(const float f[14]) {
    if (f[7] < 7.95599985f) {
        return -0.07560671;
    } else {
        if (f[4] < 77.0f) {
            if (f[3] < 1.0f) {
                return 0.04625470;
            } else {
                return -0.01057715;
            }
        } else {
            return 0.07221530;
        }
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
