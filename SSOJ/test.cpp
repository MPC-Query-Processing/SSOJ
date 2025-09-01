#include "SSOJ.h"

void DBSvrSetup(u64 partyIdx, IOService& ios, DBServer& srvs) {
    // PRNG prng(oc::ZeroBlock);
	if (partyIdx == 0) {
        PRNG prng(oc::toBlock(u64(0), u64(0)));
        Session s01(ios, "127.0.0.1:1111", SessionMode::Server, "01");
        Session s02(ios, "127.0.0.1:2222", SessionMode::Server, "02");
        srvs.init(0, s02, s01, prng);
    } else if (partyIdx == 1) {
        PRNG prng(oc::toBlock(u64(0), u64(1)));
        Session s10(ios, "127.0.0.1:1111", SessionMode::Client, "01");
        Session s12(ios, "127.0.0.1:3333", SessionMode::Server, "12");
        srvs.init(1, s10, s12, prng);
    } else {
        PRNG prng(oc::toBlock(u64(0), u64(2)));
        Session s20(ios, "127.0.0.1:2222", SessionMode::Client, "02");
    	Session s21(ios, "127.0.0.1:3333", SessionMode::Client, "12");
        srvs.init(2, s21, s20, prng);
    }
}

void CheckGetStartID(u64 partyIdx) {
    IOService ios;
    DBServer srvs;
    DBSvrSetup(partyIdx, ios, srvs);

    auto nrows = 100;

    std::vector<ColumnInfo> ColInfo = { ColumnInfo{ "A", TypeID::IntID, 64 } , ColumnInfo{ "B", TypeID::IntID, 64 } , ColumnInfo{ "C", TypeID::IntID, 64 } };
    Table R(nrows, ColInfo);

    for (auto i=0; i<nrows; ++i) {
        R.mColumns[0].mData(i, 0) = i / 10 + 1;
        R.mColumns[1].mData(i, 0) = i + 1;
        R.mColumns[2].mData(i, 0) = 0;
    }

    SharedTable SR;
    if (partyIdx == 0) {
        SR = srvs.localInput(R);
    } else {
        SR = srvs.remoteInput(0);
    }

    // GetStartID(partyIdx, srvs, SR, 0, 1, 2);
    std::cout << GetStartID(partyIdx, srvs, SR, 1, 2) << std::endl;

    STableReveal(srvs, SR);

}

void CheckUpdateWeight(u64 partyIdx) {
    IOService ios;
    DBServer srvs;
    DBSvrSetup(partyIdx, ios, srvs);

    auto nrows = 12345;

    std::vector<ColumnInfo> ColInfo = { ColumnInfo{ "A", TypeID::IntID, 64 } , ColumnInfo{ "B", TypeID::IntID, 64 } };
    Table R(nrows, ColInfo), S(nrows, ColInfo);

    for (auto i=0; i<nrows; ++i) {
        R.mColumns[0].mData(i, 0) = i / 9 + 1;
        R.mColumns[1].mData(i, 0) = 1;

        S.mColumns[0].mData(i, 0) = i / 7 + 1;
        S.mColumns[1].mData(i, 0) = 1;
    }

    SharedTable SR, SS;
    if (partyIdx == 0) {
        SR = srvs.localInput(R);
        SS = srvs.localInput(S);
    } else {
        SR = srvs.remoteInput(0);
        SS = srvs.remoteInput(0);
    }

    UpdateWeight(partyIdx, srvs, SR, 0, 1, SS, 0, 1);

    STableReveal(srvs, SR);
}

void CheckBinaryJoin(u64 partyIdx) {
    IOService ios;
    DBServer srvs;
    DBSvrSetup(partyIdx, ios, srvs);

    auto nrows = 10;

    std::vector<ColumnInfo> ColInfo = { ColumnInfo{ "A", TypeID::IntID, 64 } , ColumnInfo{ "B", TypeID::IntID, 64 }, ColumnInfo{ "W", TypeID::IntID, 64 }, ColumnInfo{ "S", TypeID::IntID, 64 } };
    Table R(nrows, ColInfo), S(nrows, ColInfo);

    for (auto i=0; i<nrows; ++i) {
        R.mColumns[0].mData(i, 0) = i + 1;
        R.mColumns[1].mData(i, 0) = i / 3 + 1;
        R.mColumns[2].mData(i, 0) = 1;
        R.mColumns[3].mData(i, 0) = 0;

        S.mColumns[0].mData(i, 0) = i / 7 + 1;
        S.mColumns[1].mData(i, 0) = i + 1;
        S.mColumns[2].mData(i, 0) = 1;
        S.mColumns[3].mData(i, 0) = 0;
    }

    SharedTable SR, SS;
    if (partyIdx == 0) {
        SR = srvs.localInput(R);
        SS = srvs.localInput(S);
    } else {
        SR = srvs.remoteInput(0);
        SS = srvs.remoteInput(0);
    }

    u64 samplesize = 10;
    SharedTable samples;
    
    SOBJ(partyIdx, srvs, SR, 1, SS, 0, samples, samplesize);

    STableReveal(srvs, samples);
}


void TestCompare(u64 partyIdx) {
    IOService ios;
    DBServer srvs;
    DBSvrSetup(partyIdx, ios, srvs);

    u64 neles = 1;

    std::vector<ColumnInfo> ColInfo = {ColumnInfo{ "A", TypeID::IntID, 64 } , ColumnInfo{ "B", TypeID::IntID, 64 }};
    Table R(neles, ColInfo);

    for (auto i=0; i<neles; ++i) {
        R.mColumns[0].mData(i, 0) = rand() % 10;
        R.mColumns[1].mData(i, 0) = i / 3 + 1;
    }

    SharedTable SR, SS;
    if (partyIdx == 0) {
        SR = srvs.localInput(R);
    } else {
        SR = srvs.remoteInput(0);
    }

    sbMatrix compa(neles, 1), compb(neles, 1), compr(neles, 64);

    compa.mShares[0](0) = 1;
    compa.mShares[1](0) = 1;

    compb.mShares[0](0) = 2;
    compb.mShares[1](0) = 2;

    BetaLibrary lib;
    // auto circ = LessThan(128);
    auto circ = lib.int_int_add(1, 1, 64);
    Sh3BinaryEvaluator eval;

    SBMatReveal(srvs, compa);
    SBMatReveal(srvs, compb);
    eval.setCir(circ, neles, srvs.mEnc.mShareGen);
    eval.setInput(0, compa);
    eval.setInput(1, compb);
    eval.asyncEvaluate(srvs.mRt.noDependencies()).get();
    eval.getOutput(0, compr);

    SBMatReveal(srvs, compr);
    aby3::i64Matrix out(compr.rows(), compr.i64Cols());
    srvs.mEnc.revealAll(srvs.mRt.mComm, compr, out);

    return;
}

void TestSort(u64 partyIdx) {
    IOService ios;
    DBServer srvs;
    DBSvrSetup(partyIdx, ios, srvs);

    auto nrows = 120000;

    Timer t;
    std::vector<ColumnInfo> ColInfo = {ColumnInfo{ "A", TypeID::IntID, 64 } , ColumnInfo{ "B", TypeID::IntID, 64 }};
    Table R(nrows, ColInfo);

    for (auto i=0; i<nrows; ++i) {
        R.mColumns[0].mData(i, 0) = rand() % 10;
        R.mColumns[1].mData(i, 0) = i + 1;
    }

    t.setTimePoint("start");
    SharedTable SR, SSR;
    if (partyIdx == 0) {
        SR = srvs.localInput(R);
        // SSR = srvs.localInput(R);
    } else {
        SR = srvs.remoteInput(0);
        // SSR = srvs.remoteInput(0);
    }
    // RadixSort(partyIdx, srvs, SR, 0, 64);
    // t.setTimePoint("radix sort end");

    t.setTimePoint("quick sort start");
    ShuffleQuickSort(partyIdx, srvs, SR, 0, 0);
    t.setTimePoint("quick sort end");

    std::cout << t << std::endl;
    std::cout << (srvs.mRt.mComm.mNext.getTotalDataSent() + srvs.mRt.mComm.mPrev.getTotalDataSent() + srvs.mRt.mComm.mNext.getTotalDataRecv() + srvs.mRt.mComm.mPrev.getTotalDataRecv()) / 1024.0 / 1024.0 << std::endl;
    // STableReveal(srvs, SR);
}

void TestGenPerm(u64 partyIdx) {
    IOService ios;
    DBServer srvs;
    DBSvrSetup(partyIdx, ios, srvs);

    auto nrows = 16;

    std::vector<ColumnInfo> ColInfo = {ColumnInfo{ "A", TypeID::IntID, 1 } , ColumnInfo{ "B", TypeID::IntID, 64 }};
    Table R(nrows, ColInfo);

    for (auto i=0; i<nrows; ++i) {
        R.mColumns[0].mData(i, 0) = rand() % 2;
        R.mColumns[1].mData(i, 0) = i / 3 + 1;
    }

    SharedTable SR, SS;
    if (partyIdx == 0) {
        SR = srvs.localInput(R);
    } else {
        SR = srvs.remoteInput(0);
    }

    SBMatReveal(srvs, SR.mColumns[0]); std::cout << std::endl;

    GenPerm(partyIdx, srvs, SR.mColumns[0], SR.mColumns[1]);

    SBMatReveal(srvs, SR.mColumns[1]);

}

void CheckLineJoin(u64 partyIdx) {
    IOService ios;
    DBServer srvs;
    DBSvrSetup(partyIdx, ios, srvs);

    auto nrows = 5;

    std::vector<ColumnInfo> ColInfo = { ColumnInfo{ "A", TypeID::IntID, 64 } , ColumnInfo{ "B", TypeID::IntID, 64 }, ColumnInfo{ "C", TypeID::IntID, 64 }, ColumnInfo{ "W", TypeID::IntID, 64 }, ColumnInfo{ "S", TypeID::IntID, 64 } };
    Table R(nrows, ColInfo);

    for (auto i=0; i<nrows; ++i) {
        R.mColumns[0].mData(i, 0) = i / 2 + 1;
        R.mColumns[1].mData(i, 0) = i + 1;
        R.mColumns[2].mData(i, 0) = i % 3 + 1;
        R.mColumns[3].mData(i, 0) = 1;
        R.mColumns[4].mData(i, 0) = 0;
    }

    std::vector<SharedTable> SR(3);
    if (partyIdx == 0) {
        SR[0] = srvs.localInput(R);
        SR[1] = srvs.localInput(R);
        SR[2] = srvs.localInput(R);
    } else {
        SR[0] = srvs.remoteInput(0);
        SR[1] = srvs.remoteInput(0);
        SR[2] = srvs.remoteInput(0);
    }

    u64 samplesize = 20;
    SharedTable samples;

    std::vector<std::pair<u64, u64>> joinkeys(2);
    joinkeys[0] = std::make_pair(2, 0);
    joinkeys[1] = std::make_pair(2, 0);
    
    SOLJ(partyIdx, srvs, SR, joinkeys, samples, samplesize);

    STableReveal(srvs, samples);
}

void Check3WayTreeJoin(u64 partyIdx) {
    IOService ios;
    DBServer srvs;
    DBSvrSetup(partyIdx, ios, srvs);

    auto nrows = 10000;

    std::vector<ColumnInfo> ColInfo = { ColumnInfo{ "A", TypeID::IntID, 64 } , ColumnInfo{ "B", TypeID::IntID, 64 }, ColumnInfo{ "C", TypeID::IntID, 64 }, ColumnInfo{ "W", TypeID::IntID, 64 }, ColumnInfo{ "S", TypeID::IntID, 64 } };
    Table R(nrows, ColInfo);

    for (auto i=0; i<nrows; ++i) {
        R.mColumns[0].mData(i, 0) = i / 10 + 1;
        R.mColumns[1].mData(i, 0) = i + 1;
        R.mColumns[2].mData(i, 0) = i % 30 + 1;
        R.mColumns[3].mData(i, 0) = 1;
        R.mColumns[4].mData(i, 0) = 0;
    }

    std::vector<SharedTable> SR(3);
    if (partyIdx == 0) {
        SR[0] = srvs.localInput(R);
        SR[1] = srvs.localInput(R);
        SR[2] = srvs.localInput(R);
    } else {
        SR[0] = srvs.remoteInput(0);
        SR[1] = srvs.remoteInput(0);
        SR[2] = srvs.remoteInput(0);
    }

    u64 samplesize = 10000;
    SharedTable samples;

    std::vector<std::pair<u64, u64>> joinkeys(2);
    joinkeys[0] = std::make_pair(0, 0);
    joinkeys[1] = std::make_pair(2, 0);
    
    SOTreeJ(partyIdx, srvs, SR, joinkeys, samples, samplesize);

    // STableReveal(srvs, samples);
}


void CheckStarJoin(u64 partyIdx) {
    IOService ios;
    DBServer srvs;
    DBSvrSetup(partyIdx, ios, srvs);

    auto nrows = 5;

    std::vector<ColumnInfo> ColInfo = { ColumnInfo{ "A", TypeID::IntID, 64 } , ColumnInfo{ "B", TypeID::IntID, 64 }, ColumnInfo{ "C", TypeID::IntID, 64 }, ColumnInfo{ "W", TypeID::IntID, 64 }, ColumnInfo{ "S", TypeID::IntID, 64 } };
    Table R(nrows, ColInfo);

    for (auto i=0; i<nrows; ++i) {
        R.mColumns[0].mData(i, 0) = i / 2 + 1;
        R.mColumns[1].mData(i, 0) = i + 1;
        R.mColumns[2].mData(i, 0) = i % 3 + 1;
        R.mColumns[3].mData(i, 0) = 1;
        R.mColumns[4].mData(i, 0) = 0;
    }

    std::vector<SharedTable> SR(4);
    if (partyIdx == 0) {
        SR[0] = srvs.localInput(R);
        SR[1] = srvs.localInput(R);
        SR[2] = srvs.localInput(R);
        SR[3] = srvs.localInput(R);
    } else {
        SR[0] = srvs.remoteInput(0);
        SR[1] = srvs.remoteInput(0);
        SR[2] = srvs.remoteInput(0);
        SR[3] = srvs.remoteInput(0);
    }

    u64 samplesize = 20;
    SharedTable samples;

    std::vector<std::pair<u64, u64>> joinkeys(2);
    joinkeys[0] = std::make_pair(2, 0);
    joinkeys[1] = std::make_pair(2, 0);
    
    SOStarJ(partyIdx, srvs, SR, {{2, 0}, {2, 0}, {2, 0}}, samples, samplesize);

    STableReveal(srvs, samples);
}


void TestBetaCircuit(u64 partyIdx) {
    IOService ios;
    DBServer srvs;
    DBSvrSetup(partyIdx, ios, srvs);

    auto nrows = 10;

    std::vector<ColumnInfo> ColInfo = { ColumnInfo{ "A", TypeID::IntID, 64 } , ColumnInfo{ "B", TypeID::IntID, 64 }, ColumnInfo{ "W", TypeID::IntID, 64 }, ColumnInfo{ "S", TypeID::IntID, 64 } };
    Table R(nrows, ColInfo), S(nrows, ColInfo);

    for (auto i=0; i<nrows; ++i) {
        R.mColumns[0].mData(i, 0) = i + 1;
        R.mColumns[1].mData(i, 0) = i / 3 + 1;
        R.mColumns[2].mData(i, 0) = 1;
        R.mColumns[3].mData(i, 0) = 0;

        S.mColumns[0].mData(i, 0) = i / 7 + 1;
        S.mColumns[1].mData(i, 0) = i + 1;
        S.mColumns[2].mData(i, 0) = 1;
        S.mColumns[3].mData(i, 0) = 0;
    }

    SharedTable SR, SS;
    if (partyIdx == 0) {
        SR = srvs.localInput(R);
        SS = srvs.localInput(S);
    } else {
        SR = srvs.remoteInput(0);
        SS = srvs.remoteInput(0);
    }

    u64 neles = 10000, nbits=64;
    sbMatrix a(neles, nbits), b(neles, nbits), c(neles, nbits), d(neles, nbits);

    for (auto i=0; i<neles; ++i) {
        a.mShares[0](i) = a.mShares[1](i) = rand() % 10000 + 1;
        b.mShares[0](i) = b.mShares[1](i) = rand() % 10000 + 1;
    }

    // std::cout << "A\n";
    // SBMatReveal(srvs, a);
    // std::cout << "B\n";
    // SBMatReveal(srvs, b);

    Timer t;
    t.setTimePoint("start");

    BetaLibrary lib;
    // auto circ = lib.int_int_add(nbits, nbits, nbits);
    // auto circ = uint_uint_div_rem(nbits, nbits, nbits, nbits);
    auto circ = subtract(nbits, nbits, nbits);
    // auto circ = greaterThanEq(nbits, nbits);
    Sh3BinaryEvaluator eval;
    eval.setCir(&circ, neles, srvs.mEnc.mShareGen);
    eval.setInput(0, a);
    eval.setInput(1, b);
    eval.asyncEvaluate(srvs.mRt.noDependencies()).get();
    eval.getOutput(0, c);
    // eval.getOutput(1, d);
    t.setTimePoint("end");

    std::cout << t << std::endl;
    // std::cout << "A/B=C\n";
    // SBMatReveal(srvs, c);
    // std::cout << "A%B=D\n";
    // SBMatReveal(srvs, d);

}

void Baseline(u64 partyIdx, uint m, uint nattrs) {
    auto start = clock();
    IOService ios;
    DBServer srvs;
    DBSvrSetup(partyIdx, ios, srvs);

    std::vector<ColumnInfo> ColInfo;
    for (auto j=0; j<nattrs; ++j) {
        ColInfo.push_back(ColumnInfo{ "A", TypeID::IntID, 64 });
    }
    Table R(m, ColInfo);

    for (auto i=0; i<m; ++i) {
        for (auto j=0; j<nattrs; ++j) {
            R.mColumns[j].mData(i, 0) = i;
        }
    }

    SharedTable SR, SSR;
    if (partyIdx == 0) {
        SR = srvs.localInput(R);
    } else {
        SR = srvs.remoteInput(0);
    }

    ShuffleQuickSort(partyIdx, srvs, SR, 0, 0);

    auto end = clock();
    std::cerr << "time cost = " << 1.0 * (end - start) / CLOCKS_PER_SEC << std::endl;
    std::cout << (srvs.mRt.mComm.mNext.getTotalDataSent() + srvs.mRt.mComm.mPrev.getTotalDataSent() + srvs.mRt.mComm.mNext.getTotalDataRecv() + srvs.mRt.mComm.mPrev.getTotalDataRecv()) / 1024.0 / 1024.0 << std::endl;
    // STableReveal(srvs, SR);
}

int main(int argc, char** argv) {
    if (argc == 0) return 0;

    // TestBetaCircuit((argv[1][0] - '0'));
    // TestCompare((argv[1][0] - '0'));
    // TestGenPerm((argv[1][0] - '0'));
    // TestSort((argv[1][0] - '0'));
    Baseline((argv[1][0] - '0'), 42848068, 4);

    // CheckGetStartID((argv[1][0] - '0'));
    // CheckUpdateWeight((argv[1][0] - '0'));
    // CheckBinaryJoin((argv[1][0] - '0'));
    // CheckLineJoin((argv[1][0] - '0'));
    // Check3WayTreeJoin((argv[1][0] - '0'));
    // CheckStarJoin((argv[1][0] - '0'));

    return 0;
}


// void TestMinus(u64 partyIdx) {
//     IOService ios;
//     DBServer srvs;
//     DBSvrSetup(partyIdx, ios, srvs);

//     auto nrows = 10;

//     std::vector<ColumnInfo> ColInfo = { ColumnInfo{ "A", TypeID::IntID, 64 } , ColumnInfo{ "B", TypeID::IntID, 64 }, ColumnInfo{ "W", TypeID::IntID, 64 }, ColumnInfo{ "S", TypeID::IntID, 64 } };
//     Table R(nrows, ColInfo), S(nrows, ColInfo);

//     for (auto i=0; i<nrows; ++i) {
//         R.mColumns[0].mData(i, 0) = i + 1;
//         R.mColumns[1].mData(i, 0) = i / 3 + 1;
//         R.mColumns[2].mData(i, 0) = 1;
//         R.mColumns[3].mData(i, 0) = 0;

//         S.mColumns[0].mData(i, 0) = i / 7 + 1;
//         S.mColumns[1].mData(i, 0) = i + 1;
//         S.mColumns[2].mData(i, 0) = 1;
//         S.mColumns[3].mData(i, 0) = 0;
//     }

//     SharedTable SR, SS;
//     if (partyIdx == 0) {
//         SR = srvs.localInput(R);
//         SS = srvs.localInput(S);
//     } else {
//         SR = srvs.remoteInput(0);
//         SS = srvs.remoteInput(0);
//     }


//     sbMatrix a(2, 64), b(2, 64), nb(2, 64), c(2, 64);
//     a.mShares[0](0) = a.mShares[1](0) = 3;
//     a.mShares[0](1) = a.mShares[1](1) = 2;
//     b.mShares[0](0) = b.mShares[1](0) = 3;
//     b.mShares[0](1) = b.mShares[1](1) = 2;
//     std::cout << "minus \n";
//     SBMatReveal(srvs, a);
//     SBMatReveal(srvs, b);

//     nb.mShares = b.mShares;
//     nb.mShares[0](0) ^= (-1);
//     nb.mShares[1](0) ^= (-1);
//     nb.mShares[0](1) ^= (-1);
//     nb.mShares[1](1) ^= (-1);
//     SBMatReveal(srvs, nb);

//     BetaLibrary lib;
//     auto circ_sub = lib.int_int_add(64, 64, 64);
//     std::cout << a.bitCount() << ' ' << b.bitCount() << ' ' << c.bitCount() << std::endl;
//     Sh3BinaryEvaluator eval_sub;
//     eval_sub.setCir(circ_sub, 2, srvs.mEnc.mShareGen);
//     eval_sub.setInput(1, a);
//     eval_sub.setInput(0, nb);
//     eval_sub.asyncEvaluate(srvs.mRt.noDependencies()).get();
//     eval_sub.getOutput(0, c);

//     SBMatReveal(srvs, c);
// }
