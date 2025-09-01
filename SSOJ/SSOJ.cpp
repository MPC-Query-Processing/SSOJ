#include "SSOJ.h"

u64 GetStartID(u64 partyIdx, DBServer& srvs, SharedTable &R, u64 WID, u64 SID) {
    u64 nrows = R.rows();
    // std::cout << ' '<< WID << ' ' << SID << std::endl;

    sbMatrix val(nrows, 64);
    val.mShares = R.mColumns[WID].mShares;
    PrefixSum(partyIdx, srvs, val);

    R.mColumns[SID].mShares[0](0) = 0;
    R.mColumns[SID].mShares[1](0) = 0;
    for (auto i=1; i<nrows; ++i) {
        R.mColumns[SID].mShares[0](i) = val.mShares[0](i-1);
        R.mColumns[SID].mShares[1](i) = val.mShares[1](i-1);
    }

    sbMatrix out(1, 64);
    out.mShares[0](0) = val.mShares[0](nrows - 1);
    out.mShares[1](0) = val.mShares[1](nrows - 1);
    aby3::i64Matrix pout(out.rows(), out.i64Cols());
    srvs.mEnc.revealAll(srvs.mRt.noDependencies(), out, pout).get();
    // SBMatReveal(srvs, out);
    return pout(0, 0);
}

void GetStartID(u64 partyIdx, DBServer& srvs, SharedTable &R, u64 KeyID, u64 WID, u64 SID) {
    u64 nrows = R.rows();
    // std::cout << KeyID << ' '<< WID << ' ' << SID << std::endl;
    // ShuffleQuickSort(partyIdx, srvs, R, KeyID);

    SharedTable RB;
    RB.mColumns.resize(2);
    RB.mColumns[0].resize(nrows, 64);
    RB.mColumns[1].resize(nrows, 64);
    RB.mColumns[0].mShares = R.mColumns[KeyID].mShares;
    RB.mColumns[1].mShares = R.mColumns[WID].mShares;

    SegmentedPrefixSum(partyIdx, srvs, RB.mColumns[0], RB.mColumns[1]);

    BetaLibrary lib;
    auto circ_eqc_key = EqualityCheckAndMuxDepthOptimized();
    Sh3BinaryEvaluator eval_eqc;

    sbMatrix a(nrows - 1, 64), b(nrows - 1, 64), c(nrows - 1, 64), ta(nrows - 1, 64);
    for (auto i=0; i<nrows - 1; ++i) {
        a.mShares[0](i) = RB.mColumns[0].mShares[0](i);
        a.mShares[1](i) = RB.mColumns[0].mShares[1](i);
        b.mShares[0](i) = RB.mColumns[0].mShares[0](i+1);
        b.mShares[1](i) = RB.mColumns[0].mShares[1](i+1);
        c.mShares[0](i) = RB.mColumns[1].mShares[0](i);
        c.mShares[1](i) = RB.mColumns[1].mShares[1](i);
    }

    eval_eqc.setCir(&circ_eqc_key, nrows - 1, srvs.mEnc.mShareGen);
    eval_eqc.setInput(0, c);
    eval_eqc.setInput(1, a);
    eval_eqc.setInput(2, b);
    eval_eqc.asyncEvaluate(srvs.mRt.noDependencies()).get();
    eval_eqc.getOutput(0, ta);


    R.mColumns[SID].mShares[0](0) = 0;
    R.mColumns[SID].mShares[1](0) = 0;
    for (auto i=1; i<nrows; ++i) {
        R.mColumns[SID].mShares[0](i) = ta.mShares[0](i-1);
        R.mColumns[SID].mShares[1](i) = ta.mShares[1](i-1);
    }
}

void UpdateWeight(u64 partyIdx, DBServer& srvs, SharedTable &R, u64 RKeyID, u64 RWID, SharedTable S, u64 SKeyID, u64 SWID, sbMatrix* tempweight) {
    u64 rnrows = R.rows(), snrows = S.rows();
    u64 nrows = rnrows + snrows;

    SharedTable T;
    T.mColumns.resize(3);
    T.mColumns[0].resize(nrows, 64);
    T.mColumns[1].resize(nrows, 64);
    T.mColumns[2].resize(nrows, 64);

    // SKeyID, i, SWID
    for (auto i=0; i<snrows; ++i) {
        T.mColumns[0].mShares[0](i) = S.mColumns[SKeyID].mShares[0](i);
        T.mColumns[0].mShares[1](i) = S.mColumns[SKeyID].mShares[1](i);
        T.mColumns[1].mShares[0](i) = i;
        T.mColumns[1].mShares[1](i) = i;
        T.mColumns[2].mShares[0](i) = S.mColumns[SWID].mShares[0](i);
        T.mColumns[2].mShares[1](i) = S.mColumns[SWID].mShares[1](i);
    }
    // RKeyID, i, RWID
    for (auto i=0; i<rnrows; ++i) {
        T.mColumns[0].mShares[0](i + snrows) = R.mColumns[RKeyID].mShares[0](i);
        T.mColumns[0].mShares[1](i + snrows) = R.mColumns[RKeyID].mShares[1](i);
        T.mColumns[1].mShares[0](i + snrows) = i + snrows;
        T.mColumns[1].mShares[1](i + snrows) = i + snrows;
        T.mColumns[2].mShares[0](i + snrows) = 0;
        T.mColumns[2].mShares[1](i + snrows) = 0;
    }

    // std::cout << "before sort\n";
    // STableReveal(srvs, T);

    ShuffleQuickSort(partyIdx, srvs, T, 0);

    // std::cout << "after sort\n";
    // STableReveal(srvs, T);

    sbMatrix k(nrows, 64), v(nrows, 64);
    k.mShares = T.mColumns[0].mShares;
    v.mShares = T.mColumns[2].mShares;
    SegmentedPrefixSum(partyIdx, srvs, k, v);
    T.mColumns[2].mShares = v.mShares;

    // std::cout << "after prefix sum\n";
    // STableReveal(srvs, T);

    Permutation perm;
    perm.RandPerm(partyIdx, srvs, T);

    // std::cout << "after random shuffle\n";
    // STableReveal(srvs, T);

    sbMatrix colid(nrows, 64);
    colid = T.mColumns[1];
    i64Matrix out(colid.rows(), colid.i64Cols());
    srvs.mEnc.revealAll(srvs.mRt.noDependencies(), colid, out).get();
    // for (auto i=0; i<nrows; ++i) {
    //     std::cout << i << ' ' << out(i, 0) << std::endl;
    // }

    sbMatrix a(rnrows, 64), b(rnrows, 64), c(rnrows, 64);
    for (auto i=0; i<nrows; ++i) {
        if (out(i, 0) >= snrows && out(i, 0) < nrows) {
            a.mShares[0](out(i, 0) - snrows) = T.mColumns[2].mShares[0](i);
            a.mShares[1](out(i, 0) - snrows) = T.mColumns[2].mShares[1](i);
        }
    }
    b.mShares = R.mColumns[RWID].mShares;

    // SBMatReveal(srvs, a);
    // SBMatReveal(srvs, b);

    BetaLibrary lib;
    auto circ_mult = lib.int_int_mult(64, 64, 64, BetaLibrary::Optimized::Depth);
    Sh3BinaryEvaluator eval_mult;
    eval_mult.setCir(circ_mult, rnrows, srvs.mEnc.mShareGen);
    eval_mult.setInput(0, a);
    eval_mult.setInput(1, b);
    eval_mult.asyncEvaluate(srvs.mRt.noDependencies()).get();
    eval_mult.getOutput(0, c);

    R.mColumns[RWID].mShares = c.mShares;

    if (tempweight != nullptr) {
        (*tempweight).mShares = a.mShares;
    }
}

void GetSamples(u64 partyIdx, DBServer& srvs, SharedTable R, u64 RSID, std::vector<u64> getIDs, sbMatrix &pick_ids, SharedTable &S) {
    u64 rnrows = R.rows(), ncols = R.mColumns.size();
    u64 pnrows = pick_ids.rows(), nrows = rnrows + pnrows;
    SharedTable T;
    T.mColumns.resize(ncols + 2);

    for (auto i=0; i<ncols; ++i) {
        T.mColumns[i].resize(nrows, 64);
        for (auto j=0; j<rnrows; ++j) {
            if (j == 0) {
                T.mColumns[i].mShares[0](j) = R.mColumns[i].mShares[0](j);
                T.mColumns[i].mShares[1](j) = R.mColumns[i].mShares[1](j);
            } else {
                T.mColumns[i].mShares[0](j) = R.mColumns[i].mShares[0](j) ^ R.mColumns[i].mShares[0](j-1);
                T.mColumns[i].mShares[1](j) = R.mColumns[i].mShares[1](j) ^ R.mColumns[i].mShares[1](j-1);
            }
            
        }
        for (auto j=rnrows; j<nrows; ++j) {
            T.mColumns[i].mShares[0](j) = 0;
            T.mColumns[i].mShares[1](j) = 0;   
        }
    }
    T.mColumns[ncols].resize(nrows, 64);
    for (auto j=0; j<rnrows; ++j) {
        T.mColumns[ncols].mShares[0](j) = R.mColumns[RSID].mShares[0](j);
        T.mColumns[ncols].mShares[1](j) = R.mColumns[RSID].mShares[1](j);
    }
    for (auto j=rnrows; j<nrows; ++j) {
        T.mColumns[ncols].mShares[0](j) = pick_ids.mShares[0](j - rnrows);
        T.mColumns[ncols].mShares[1](j) = pick_ids.mShares[1](j - rnrows);
    }

    T.mColumns[ncols+1].resize(nrows, 64);
    for (auto j=0; j<nrows; ++j) {
        T.mColumns[ncols+1].mShares[0](j) = j;
        T.mColumns[ncols+1].mShares[1](j) = j;
    }

    // STableReveal(srvs, T);

    ShuffleQuickSort(partyIdx, srvs, T, ncols, 0);

    // STableReveal(srvs, T);

    for (auto i=0; i<ncols; ++i) {
        for (auto j=1; j<nrows; ++j) {
            T.mColumns[i].mShares[0](j) = T.mColumns[i].mShares[0](j) ^ T.mColumns[i].mShares[0](j-1);
            T.mColumns[i].mShares[1](j) = T.mColumns[i].mShares[1](j) ^ T.mColumns[i].mShares[1](j-1);
        }
    }

    // std::cout << " after prefix copy \n " ;
    // STableReveal(srvs, T);

    Permutation perm;
    perm.RandPerm(partyIdx, srvs, T);

    // STableReveal(srvs, T);

    sbMatrix colid(nrows, 64);
    colid = T.mColumns[ncols + 1];
    i64Matrix out(colid.rows(), colid.i64Cols());
    srvs.mEnc.revealAll(srvs.mRt.noDependencies(), colid, out).get();

    // for (auto i=0; i<out.size(); ++i) {
    //     std::cout << out(i, 0) << " , ";
    // }
    // std::cout << std::endl;

    sbMatrix a(pnrows, 64), b(pnrows, 64), c(pnrows, 64);
    a.mShares = pick_ids.mShares;

    u64 startcols = S.mColumns.size(), endcols = startcols + getIDs.size();
    S.mColumns.resize(endcols);
    for (auto i=startcols; i<endcols; ++i) {
        S.mColumns[i].resize(pnrows, 64);
    }
    for (auto i=0; i<nrows; ++i) {
        if (out(i, 0) >= rnrows && out(i, 0) < nrows) {
            for (auto j : getIDs) {
                S.mColumns[startcols + j].mShares[0](out(i, 0) - rnrows) = T.mColumns[j].mShares[0](i);
                S.mColumns[startcols + j].mShares[1](out(i, 0) - rnrows) = T.mColumns[j].mShares[1](i);
            }
            b.mShares[0](out(i, 0) - rnrows) = T.mColumns[RSID].mShares[0](i);
            b.mShares[1](out(i, 0) - rnrows) = T.mColumns[RSID].mShares[1](i);
        }
    }

    // STableReveal(srvs, S);

    // a - b = a + (-b) = a + (1 + (b ^ (-1)))
    sbMatrix nb(pnrows, 64), ones(pnrows, 64), c1(pnrows, 64);
    for (auto i=0; i<pnrows; ++i) {
        nb.mShares[0](i) = b.mShares[0](i) ^ (-1);
        nb.mShares[1](i) = b.mShares[1](i) ^ (-1);
        ones.mShares[0](i) = 1;
        ones.mShares[1](i) = 1;
    }
    BetaLibrary lib;
    auto circ_sub = lib.int_int_add(64, 64, 64);
    Sh3BinaryEvaluator eval_sub, eval_sub2;
    eval_sub.setCir(circ_sub, pnrows, srvs.mEnc.mShareGen);
    eval_sub.setInput(0, a);
    eval_sub.setInput(1, nb);
    eval_sub.asyncEvaluate(srvs.mRt.noDependencies()).get();
    eval_sub.getOutput(0, c1);
    eval_sub2.setCir(circ_sub, pnrows, srvs.mEnc.mShareGen);
    eval_sub2.setInput(0, c1);
    eval_sub2.setInput(1, ones);
    eval_sub2.asyncEvaluate(srvs.mRt.noDependencies()).get();
    eval_sub2.getOutput(0, c);

    pick_ids.mShares = c.mShares;
    // std::cout << " pick ids \n";
    // SBMatReveal(srvs, pick_ids);
}

void GetSamples(u64 partyIdx, DBServer& srvs, SharedTable R, u64 RKID, u64 RSID, std::vector<u64> getIDs, u64 key_id, sbMatrix &pick_ids, SharedTable &S) {
    u64 rnrows = R.rows(), ncols = R.mColumns.size();
    u64 pnrows = pick_ids.rows(), nrows = rnrows + pnrows;

    SharedTable T;
    T.mColumns.resize(ncols + 2);

    for (auto i=0; i<ncols; ++i) {
        T.mColumns[i].resize(nrows, 64);
        for (auto j=0; j<rnrows; ++j) {
            if (j == 0) {
                T.mColumns[i].mShares[0](j) = R.mColumns[i].mShares[0](j);
                T.mColumns[i].mShares[1](j) = R.mColumns[i].mShares[1](j);
            } else {
                T.mColumns[i].mShares[0](j) = R.mColumns[i].mShares[0](j) ^ R.mColumns[i].mShares[0](j-1);
                T.mColumns[i].mShares[1](j) = R.mColumns[i].mShares[1](j) ^ R.mColumns[i].mShares[1](j-1);
            }
            
        }
        for (auto j=rnrows; j<nrows; ++j) {
            T.mColumns[i].mShares[0](j) = 0;
            T.mColumns[i].mShares[1](j) = 0;   
        }
    }
    // std::cout << ncols << ' ' << nrows << std::endl;
    T.mColumns[ncols].resize(nrows, 64);
    for (auto j=0; j<rnrows; ++j) {
        T.mColumns[ncols].mShares[0](j) = ((R.mColumns[RKID].mShares[0](j) & 0xffff) << 32) + (R.mColumns[RSID].mShares[0](j) & 0xffff);
        T.mColumns[ncols].mShares[1](j) = ((R.mColumns[RKID].mShares[1](j) & 0xffff) << 32) + (R.mColumns[RSID].mShares[1](j) & 0xffff);
    }
    for (auto j=rnrows; j<nrows; ++j) {
        T.mColumns[ncols].mShares[0](j) = ((S.mColumns[key_id].mShares[0](j - rnrows) & 0xffff) << 32) + (pick_ids.mShares[0](j - rnrows) & 0xffff);
        T.mColumns[ncols].mShares[1](j) = ((S.mColumns[key_id].mShares[1](j - rnrows) & 0xffff) << 32) + (pick_ids.mShares[1](j - rnrows) & 0xffff);
    }

    T.mColumns[ncols+1].resize(nrows, 64);
    for (auto j=0; j<nrows; ++j) {
        T.mColumns[ncols+1].mShares[0](j) = j;
        T.mColumns[ncols+1].mShares[1](j) = j;
    }

    // std::cout << std::endl;
    // SBMatReveal(srvs, keys);
    // SBMatReveal(srvs, pick_ids);
    // SBMatReveal(srvs, T.mColumns[ncols]);
    // std::cout << std::endl;

    // STableReveal(srvs, T);

    ShuffleQuickSort(partyIdx, srvs, T, ncols, 0);

    // STableReveal(srvs, T);

    for (auto i=0; i<ncols; ++i) {
        for (auto j=1; j<nrows; ++j) {
            T.mColumns[i].mShares[0](j) = T.mColumns[i].mShares[0](j) ^ T.mColumns[i].mShares[0](j-1);
            T.mColumns[i].mShares[1](j) = T.mColumns[i].mShares[1](j) ^ T.mColumns[i].mShares[1](j-1);
        }
    }

    // std::cout << " after prefix copy \n " ;
    // STableReveal(srvs, T);

    Permutation perm;
    perm.RandPerm(partyIdx, srvs, T);

    // STableReveal(srvs, T);

    sbMatrix colid(nrows, 64);
    colid = T.mColumns[ncols + 1];
    i64Matrix out(colid.rows(), colid.i64Cols());
    srvs.mEnc.revealAll(srvs.mRt.noDependencies(), colid, out).get();

    // for (auto i=0; i<out.size(); ++i) {
    //     std::cout << out(i, 0) << " , ";
    // }
    // std::cout << std::endl;
    
    sbMatrix a(pnrows, 64), b(pnrows, 64), c(pnrows, 64);
    a.mShares = pick_ids.mShares;

    u64 startcols = S.mColumns.size(), endcols = startcols + getIDs.size();
    S.mColumns.resize(endcols);
    for (auto i=startcols; i<endcols; ++i) {
        S.mColumns[i].resize(pnrows, 64);
    }
    for (auto i=0; i<nrows; ++i) {
        if (out(i, 0) >= rnrows && out(i, 0) < nrows) {
            for (auto j : getIDs) {
                S.mColumns[startcols + j].mShares[0](out(i, 0) - rnrows) = T.mColumns[j].mShares[0](i);
                S.mColumns[startcols + j].mShares[1](out(i, 0) - rnrows) = T.mColumns[j].mShares[1](i);
            }
            b.mShares[0](out(i, 0) - rnrows) = T.mColumns[RSID].mShares[0](i);
            b.mShares[1](out(i, 0) - rnrows) = T.mColumns[RSID].mShares[1](i);
        }
    }

    // a - b = a + (-b) = a + (1 + (b ^ (-1)))
    sbMatrix nb(pnrows, 64), ones(pnrows, 64), c1(pnrows, 64);
    for (auto i=0; i<pnrows; ++i) {
        nb.mShares[0](i) = b.mShares[0](i) ^ (-1);
        nb.mShares[1](i) = b.mShares[1](i) ^ (-1);
        ones.mShares[0](i) = 1;
        ones.mShares[1](i) = 1;
    }
    BetaLibrary lib;
    auto circ_sub = lib.int_int_add(64, 64, 64);
    Sh3BinaryEvaluator eval_sub, eval_sub2;
    eval_sub.setCir(circ_sub, pnrows, srvs.mEnc.mShareGen);
    eval_sub.setInput(0, a);
    eval_sub.setInput(1, nb);
    eval_sub.asyncEvaluate(srvs.mRt.noDependencies()).get();
    eval_sub.getOutput(0, c1);
    eval_sub2.setCir(circ_sub, pnrows, srvs.mEnc.mShareGen);
    eval_sub2.setInput(0, c1);
    eval_sub2.setInput(1, ones);
    eval_sub2.asyncEvaluate(srvs.mRt.noDependencies()).get();
    eval_sub2.getOutput(0, c);

    pick_ids.mShares = c.mShares;
    // std::cout << " pick ids \n";
    // SBMatReveal(srvs, pick_ids);
}

void SOBJ(u64 partyIdx, DBServer& srvs, SharedTable R, u64 RKID, SharedTable S, u64 SKID, SharedTable &samples, u64 samplesize) {
    Timer t;
    t.setTimePoint("start");

    u64 RSID = R.mColumns.size() - 1, RWID = R.mColumns.size() - 2;
    u64 SSID = S.mColumns.size() - 1, SWID = S.mColumns.size() - 2;

    GetStartID(partyIdx, srvs, S, SKID, SWID, SSID);
    // t.setTimePoint("Get S's start_id");

    UpdateWeight(partyIdx, srvs, R, RKID, RWID, S, SKID, SWID);
    // t.setTimePoint("Get R's weight");

    u64 outsize = GetStartID(partyIdx, srvs, R, RWID, RSID);
    // t.setTimePoint("Get R's start_id and join size");
    t.setTimePoint("U1");

    // STableReveal(srvs, SR);

    std::cout << "join size = " << outsize << std::endl;

    sbMatrix sample_ids(samplesize, 64);
    for (auto i=0; i<samplesize; ++i) {
        sample_ids.mShares[0](i) = i+1;
        sample_ids.mShares[1](i) = i+1;
    }

    std::vector<u64> getIDs(RWID);
    std::iota(getIDs.begin(), getIDs.end(), 0);
    // for(auto i : getIDs) {std::cout << i << ' ';} std::cout << std::endl;
    GetSamples(partyIdx, srvs, R, RSID, getIDs, sample_ids, samples);
    t.setTimePoint("Get samples from R");

    getIDs.resize(SWID);
    std::iota(getIDs.begin(), getIDs.end(), 0);
    // for(auto i : getIDs) {std::cout << i << ' ';} std::cout << std::endl;
    GetSamples(partyIdx, srvs, S, SKID, SSID, getIDs, RKID, sample_ids, samples);
    t.setTimePoint("Get samples from S");

    std::cout << t << std::endl;
    // STableReveal(srvs, samples);
}

void SOLJ(u64 partyIdx, DBServer& srvs, std::vector<SharedTable> R, std::vector<std::pair<u64, u64>> KID, SharedTable &samples, u64 samplesize) {
    Timer t;
    t.setTimePoint("start");

    auto m = R.size();

    std::vector<u64> ncols(m);
    for (auto i=0; i<m; ++i) {
        ncols[i] = R[i].mColumns.size();
    }
    GetStartID(partyIdx, srvs, R[m-1], KID[m-2].second, ncols[m-1]-2, ncols[m-1]-1);
    // t.setTimePoint("Get start_id");
    // STableReveal(srvs, R[m-1]);

    u64 joinsize = 0;
    for (int i=m-2; i>=0; --i) {
        UpdateWeight(partyIdx, srvs, R[i], KID[i].first, ncols[i]-2, R[i+1], KID[i].second, ncols[i+1]-2);
        // t.setTimePoint("Get weight");
        if (i == 0) {
            joinsize = GetStartID(partyIdx, srvs, R[i], ncols[i]-2, ncols[i]-1);
        } else {
            GetStartID(partyIdx, srvs, R[i], KID[i-1].second, ncols[i]-2, ncols[i]-1);
        }
        t.setTimePoint("Get U");
        // STableReveal(srvs, R[i]);
    }

    std::cout << "join size = " << joinsize << std::endl;

    sbMatrix sample_ids(samplesize, 64);
    for (auto i=0; i<samplesize; ++i) {
        sample_ids.mShares[0](i) = i;
        sample_ids.mShares[1](i) = i;
    }

    u64 scols = 0;
    for (auto i=0; i<m; ++i) {
        std::vector<u64> getIDs(ncols[i]-2);
        std::iota(getIDs.begin(), getIDs.end(), 0);
        if (i == 0) {
            GetSamples(partyIdx, srvs, R[i], ncols[i]-1, getIDs, sample_ids, samples);
            scols = KID[i].first;
        } else {
            u64 cols = samples.mColumns.size();
            GetSamples(partyIdx, srvs, R[i], KID[i-1].second, ncols[i]-1, getIDs, scols, sample_ids, samples);
            scols = cols + KID[i].first;
        }
        t.setTimePoint("Get samples");
        // STableReveal(srvs, samples);
        // SBMatReveal(srvs, sample_ids);
    }
    std::cout << t << std::endl;
    return;
}

bool areDistint(BetaCircuit& cd, const BetaBundle& a1, const BetaBundle& a2) {
	for (u64 i = 0; i < a1.mWires.size(); ++i)
	{
		if (cd.isConst(a1.mWires[i]) == false &&
			std::find(a2.mWires.begin(), a2.mWires.end(), a1.mWires[i]) != a2.mWires.end())
			return false;
	}
	return true;
}

void subtract_build(BetaCircuit& cd, const BetaBundle& a1, const BetaBundle& a2, const BetaBundle& diff, const BetaBundle& temps) {
	// we are computing a1 - a2 = diff
	// diff is computed as a1[i] ^ a2[i] ^ borrow[i-1]
	// borrow[i] is computed as
	//
	//  a1[i] ------*--*-------------------*
	//              |  |                   |
	//              |  >= xor ---*         >= xor --- borrow[i]
	//              |  |         |         |
	//  a2[i] ------|--*          >= or ---*
	//              |            |
	//              >==== xor ---*
	//              |
	// borrow[i-1] -*

    if (diff.mWires.size() > std::max<u64>(a1.mWires.size(), a2.mWires.size()) + 1)
        throw std::runtime_error(LOCATION);


    // if (!areDistint(a2, diff) || !areDistint(a1, diff))
    //     throw std::runtime_error("must be distinct " LOCATION);

    u64 a1Size = a1.mWires.size();
    u64 a2Size = a2.mWires.size();
    u64 minSize = diff.mWires.size();

    BetaWire borrow = temps.mWires[0];
    BetaWire aXorBorrow = temps.mWires[1];
    BetaWire temp1 = temps.mWires[2];
    BetaWire temp2 = temps.mWires[3];
    const std::vector<BetaWire>& d = diff.mWires;

        // we are computing a1 - a2 = diff
        // diff is computed as a1[i] ^ a2[i] ^ borrow[i-1]
        // borrow[i] is computed as
        //
        //  a1[i] ------*--*-------------------*
        //              |  |                   |
        //              |  >= xor ---*         >= xor --- borrow[i]
        //              |  |         |         |
        //  a2[i] ------|--*          >= or ---*
        //              |            |
        //              >==== xor ---*
        //              |
        // borrow[i-1] -*

    u64 i = 0;
    if (minSize)
    {
        cd.addGate(a1.mWires[0], a2.mWires[0], GateType::Xor, diff.mWires[0]);
        ++i;

        if (minSize > 1)
        {
            cd.addGate(a1.mWires[0], a2.mWires[0], GateType::na_And, borrow);
            // cd.addGate(a1.mWires[0], a2.mWires[0], GateType::na_And, bor.mWires[0]);

            u64 a1Idx = std::min<u64>(1, a1Size - 1);
            u64 a2Idx = std::min<u64>(1, a2Size - 1);

                // second bit is the xor of borrow and input;
            cd.addGate(borrow, a1.mWires[a1Idx], GateType::Xor, aXorBorrow);
            cd.addGate(aXorBorrow, a2.mWires[a2Idx], GateType::Xor, d[1]);
            ++i;

            // cd.addPrint("diff 1\n");
            // cd.addPrint(d[1]);

            for (; i < minSize; ++i)
            {
                // compute the borrow of the previous bit which itself has a borrow in.
                cd.addGate(a1.mWires[a1Idx], a2.mWires[a2Idx], GateType::Xor, temp1);
                // cd.addGate(aXorBorrow, temp1, GateType::Or, temp2);
                cd.addGate(aXorBorrow, temp1, GateType::And, temp2);
                cd.addGate(aXorBorrow, temp1, GateType::Xor, temp1);
                cd.addGate(temp1, temp2, GateType::Xor, temp2);
                cd.addGate(temp2, a1.mWires[a1Idx], GateType::Xor, borrow);

                // cd.addPrint("borrow " + std::to_string(i) + "\n");
                // cd.addPrint(borrow);


                // cd.addGate(a1.mWires[a1Idx], a2.mWires[a2Idx], GateType::Xor, bor.mWires[i-1]);
                // cd.addGate(aXorBorrow, temp1, GateType::Xor, bor.mWires[i-1]);
                // cd.addGate(temp2, a1.mWires[a1Idx], GateType::Xor, bor.mWires[i-1]);

                a1Idx = std::min<u64>(i, a1Size - 1);
                a2Idx = std::min<u64>(i, a2Size - 1);

                // compute the difference as the xor of the input and prev borrow.
                cd.addGate(borrow, a1.mWires[a1Idx], GateType::Xor, aXorBorrow);
                cd.addGate(aXorBorrow, a2.mWires[a2Idx], GateType::Xor, d[i]);
            }
        }
    }
}

void greaterThanEq_build(BetaCircuit& cd, const BetaBundle& a1, const BetaBundle& a2, const BetaBundle& out) {
	// lessThan_build(cd, a1, a2, out);
    if (out.size() != 1)
		throw RTE_LOC;

	auto s = std::max(a1.size(), a2.size()) + 1;
	BetaBundle temps(4);
	cd.addTempWireBundle(temps);
	BetaBundle diff(s);
    cd.addTempWireBundle(diff);
	
    u64 a1Size = a1.mWires.size();
    u64 a2Size = a2.mWires.size();
    u64 minSize = diff.mWires.size();

    BetaWire borrow = temps.mWires[0];
    BetaWire aXorBorrow = temps.mWires[1];
    BetaWire temp1 = temps.mWires[2];
    BetaWire temp2 = temps.mWires[3];
    const std::vector<BetaWire>& d = diff.mWires;

        // we are computing a1 - a2 = diff
        // diff is computed as a1[i] ^ a2[i] ^ borrow[i-1]
        // borrow[i] is computed as
        //
        //  a1[i] ------*--*-------------------*
        //              |  |                   |
        //              |  >= xor ---*         >= xor --- borrow[i]
        //              |  |         |         |
        //  a2[i] ------|--*          >= or ---*
        //              |            |
        //              >==== xor ---*
        //              |
        // borrow[i-1] -*

    u64 i = 0;
    if (minSize)
    {
        cd.addGate(a1.mWires[0], a2.mWires[0], GateType::Xor, diff.mWires[0]);
        ++i;

        if (minSize > 1)
        {
            cd.addGate(a1.mWires[0], a2.mWires[0], GateType::na_And, borrow);
            // cd.addGate(a1.mWires[0], a2.mWires[0], GateType::na_And, bor.mWires[0]);

            u64 a1Idx = std::min<u64>(1, a1Size - 1);
            u64 a2Idx = std::min<u64>(1, a2Size - 1);

                // second bit is the xor of borrow and input;
            cd.addGate(borrow, a1.mWires[a1Idx], GateType::Xor, aXorBorrow);
            cd.addGate(aXorBorrow, a2.mWires[a2Idx], GateType::Xor, d[1]);
            ++i;

            // cd.addPrint("diff 1\n");
            // cd.addPrint(d[1]);

            for (; i < minSize; ++i)
            {
                // compute the borrow of the previous bit which itself has a borrow in.
                cd.addGate(a1.mWires[a1Idx], a2.mWires[a2Idx], GateType::Xor, temp1);
                // cd.addGate(aXorBorrow, temp1, GateType::Or, temp2);
                cd.addGate(aXorBorrow, temp1, GateType::And, temp2);
                cd.addGate(aXorBorrow, temp1, GateType::Xor, temp1);
                cd.addGate(temp1, temp2, GateType::Xor, temp2);
                cd.addGate(temp2, a1.mWires[a1Idx], GateType::Xor, borrow);

                // cd.addPrint("borrow " + std::to_string(i) + "\n");
                // cd.addPrint(borrow);


                // cd.addGate(a1.mWires[a1Idx], a2.mWires[a2Idx], GateType::Xor, bor.mWires[i-1]);
                // cd.addGate(aXorBorrow, temp1, GateType::Xor, bor.mWires[i-1]);
                // cd.addGate(temp2, a1.mWires[a1Idx], GateType::Xor, bor.mWires[i-1]);

                a1Idx = std::min<u64>(i, a1Size - 1);
                a2Idx = std::min<u64>(i, a2Size - 1);

                // compute the difference as the xor of the input and prev borrow.
                cd.addGate(borrow, a1.mWires[a1Idx], GateType::Xor, aXorBorrow);
                cd.addGate(aXorBorrow, a2.mWires[a2Idx], GateType::Xor, d[i]);

                if (i == minSize - 1) {
                    cd.addGate(aXorBorrow, a2.mWires[a2Idx], GateType::Nxor, out.mWires[0]);
                }
            }
        }
    }
}

BetaCircuit subtract(u64 aSize, u64 bSize, u64 cSize) {
    BetaCircuit cd;

    BetaBundle a(aSize);
    BetaBundle b(bSize);
    BetaBundle c(cSize);
    BetaBundle temp(4);

    cd.addInputBundle(a);
    cd.addInputBundle(b);

    cd.addTempWireBundle(temp);

    cd.addOutputBundle(c);

    // BetaLibrary::int_int_subtract_build(cd, a, b, c, temp);
    subtract_build(cd, a, b, c, temp);

    return cd;
}

BetaCircuit greaterThanEq(u64 aSize, u64 bSize) {
    BetaCircuit cd;

    BetaBundle a(aSize);
    BetaBundle b(bSize);
    BetaBundle c(1);

    cd.addInputBundle(a);
    cd.addInputBundle(b);
    cd.addOutputBundle(c);

    greaterThanEq_build(cd, a, b, c);

    return cd;
}

BetaCircuit uint_uint_div_rem(u64 aSize, u64 bSize, u64 cSize, u64 dSize) {
    BetaCircuit cd;

    BetaBundle dividend(aSize);
    BetaBundle divider(bSize);
    BetaBundle quotient(cSize);
    BetaBundle rem(dSize);

    cd.addInputBundle(dividend);
    cd.addInputBundle(divider);

    cd.addOutputBundle(quotient);
    cd.addOutputBundle(rem);
    
	BetaBundle doSubtract(1), temp(4), ssub(dividend.mWires.size());

	cd.addTempWireBundle(ssub);
	cd.addTempWireBundle(temp);

	u64 shifts = quotient.mWires.size() - 1;
	BetaBundle xtra(shifts + 1);
	cd.addTempWireBundle(xtra);
	BetaBundle remainder, remTemp;

	for (i64 i = shifts; i >= 0; --i)
	{
		remainder.mWires.insert(remainder.mWires.begin(), dividend.mWires[i]);
		remTemp.mWires.push_back(xtra.mWires.back());
		xtra.mWires.pop_back();

		doSubtract.mWires[0] = quotient.mWires[i];

		greaterThanEq_build(cd, remainder, divider, doSubtract);

		BetaBundle sub;
		sub.mWires.insert(sub.mWires.begin(), ssub.mWires.begin(), ssub.mWires.begin() + std::min(divider.mWires.size(), remainder.mWires.size()));

		//for (auto& wire : divider.mWires)
		for (u64 j = 0; j < sub.mWires.size(); ++j)
			cd.addGate(divider.mWires[j], doSubtract.mWires[0], GateType::And, sub.mWires[j]);

        if (i == 0) {
            subtract_build(cd, remainder, sub, rem, temp);
        } else {
            subtract_build(cd, remainder, sub, remTemp, temp);
        }

        std::swap(remTemp.mWires, remainder.mWires);
	}

    // rem.mWires = remainder.mWires;
    return cd;
}

// a / b = c ... d
void DivRem(DBServer& srvs, sbMatrix a, sbMatrix b, sbMatrix &c, sbMatrix&d) {
    u64 neles = a.rows();
    auto circ = uint_uint_div_rem(64, 64, 64, 64);
    Sh3BinaryEvaluator eval;
    eval.setCir(&circ, neles, srvs.mEnc.mShareGen);
    // std::cout << "A\n"; SBMatReveal(srvs, a);
    // std::cout << "B\n"; SBMatReveal(srvs, b);

    eval.setInput(0, a);
    eval.setInput(1, b);
    eval.asyncEvaluate(srvs.mRt.noDependencies()).get();
    eval.getOutput(0, c);
    eval.getOutput(1, d);

    // std::cout << "A/B = C\n"; SBMatReveal(srvs, c);
    // std::cout << "A%B = D\n"; SBMatReveal(srvs, d);
    return;
}

void SOTreeJ(u64 partyIdx, DBServer& srvs, std::vector<SharedTable> R, std::vector<std::pair<u64, u64>> KID, SharedTable &samples, u64 samplesize) {
    Timer t;
    t.setTimePoint("start");

    auto m = R.size();

    std::vector<u64> ncols(m);
    for (auto i=0; i<m; ++i) {
        ncols[i] = R[i].mColumns.size();
    }

    assert (m == 3);

    GetStartID(partyIdx, srvs, R[2], KID[1].second, ncols[2]-2, ncols[2]-1);
    // t.setTimePoint("Get start_id");

    GetStartID(partyIdx, srvs, R[1], KID[0].second, ncols[1]-2, ncols[1]-1);
    // t.setTimePoint("Get start_id");

    u64 joinsize = 0;
    
    UpdateWeight(partyIdx, srvs, R[0], KID[1].first, ncols[0]-2, R[2], KID[1].second, ncols[2]-2);
    t.setTimePoint("Get U1");

    sbMatrix tempweight(R[0].rows(), 64);
    UpdateWeight(partyIdx, srvs, R[0], KID[0].first, ncols[0]-2, R[1], KID[0].second, ncols[1]-2, &tempweight);
    t.setTimePoint("Get U2");

    joinsize = GetStartID(partyIdx, srvs, R[0], ncols[0]-2, ncols[0]-1);

    // t.setTimePoint("Get start_id");

    std::cout << "join size = " << joinsize << std::endl;

    sbMatrix sample_ids(samplesize, 64);
    for (auto i=0; i<samplesize; ++i) {
        sample_ids.mShares[0](i) = i;
        sample_ids.mShares[1](i) = i;
    }

    // STableReveal(srvs, R[0]);

    std::vector<u64> getIDs(ncols[0]-1);
    std::iota(getIDs.begin(), getIDs.end(), 0);
    // current weight is w1 * w2; but now we need w1 only
    // for (auto i : getIDs) {std::cout << i << ' ';}std::cout << std::endl;
    R[0].mColumns[ncols[0]-2].mShares = tempweight.mShares;

    // STableReveal(srvs, R[0]);
    // SBMatReveal(srvs, sample_ids);
    GetSamples(partyIdx, srvs, R[0], ncols[0]-1, getIDs, sample_ids, samples);
    t.setTimePoint("Get samples from R1");

    // STableReveal(srvs, samples);

    sbMatrix sample_ids_1(samplesize, 64), sample_ids_2(samplesize, 64);
    DivRem(srvs, sample_ids, samples.mColumns[ncols[0]-2], sample_ids_2, sample_ids_1);
    samples.mColumns.pop_back();
    // SBMatReveal(srvs, sample_ids_1);
    // SBMatReveal(srvs, sample_ids_2);
    t.setTimePoint("Get sample_ids of R2 and R3");

    getIDs.resize(ncols[1]-2);
    std::iota(getIDs.begin(), getIDs.end(), 0);
    GetSamples(partyIdx, srvs, R[1], KID[0].second, ncols[1]-1, getIDs, KID[0].first, sample_ids_1, samples);
    t.setTimePoint("Get samples from R2");

    getIDs.resize(ncols[2]-2);
    std::iota(getIDs.begin(), getIDs.end(), 0);
    GetSamples(partyIdx, srvs, R[2], KID[1].second, ncols[2]-1, getIDs, KID[1].first, sample_ids_2, samples);
    t.setTimePoint("Get samples from R3");

    std::cout << t << std::endl;
}


void SOStarJ(u64 partyIdx, DBServer& srvs, std::vector<SharedTable> R, std::vector<std::pair<u64, u64>> KID, SharedTable &samples, u64 samplesize) {
    Timer t;
    t.setTimePoint("start");

    auto m = R.size();

    std::vector<u64> ncols(m);
    for (auto i=0; i<m; ++i) {
        ncols[i] = R[i].mColumns.size();
    }

    assert (m == 3);

    GetStartID(partyIdx, srvs, R[3], KID[2].second, ncols[3]-2, ncols[3]-1);
    // t.setTimePoint("Get start_id of R4");

    GetStartID(partyIdx, srvs, R[2], KID[1].second, ncols[2]-2, ncols[2]-1);
    // t.setTimePoint("Get start_id of R3");
    
    UpdateWeight(partyIdx, srvs, R[1], KID[2].first, ncols[1]-2, R[3], KID[2].second, ncols[3]-2); // R2 join R4
    t.setTimePoint("U1");
    sbMatrix tempweight(R[0].rows(), 64);
    UpdateWeight(partyIdx, srvs, R[1], KID[1].first, ncols[1]-2, R[2], KID[1].second, ncols[2]-2, &tempweight); // R2 join R3
    GetStartID(partyIdx, srvs, R[1], KID[0].second, ncols[1]-2, ncols[1]-1);
    // t.setTimePoint("Get start_id of R1");
    t.setTimePoint("U2");

    // STableReveal(srvs, R[1]);

    u64 joinsize = 0;
    UpdateWeight(partyIdx, srvs, R[0], KID[0].first, ncols[0]-2, R[1], KID[0].second, ncols[1]-2); // R1 join R2
    joinsize = GetStartID(partyIdx, srvs, R[0], ncols[0]-2, ncols[0]-1);
    // t.setTimePoint("Get start_id of R0");
    t.setTimePoint("U3");
    // STableReveal(srvs, R[0]);

    std::cout << "join size = " << joinsize << std::endl;

    sbMatrix sample_ids(samplesize, 64);
    for (auto i=0; i<samplesize; ++i) {
        sample_ids.mShares[0](i) = i;
        sample_ids.mShares[1](i) = i;
    }

    std::vector<u64> getIDs(ncols[0]-2);
    std::iota(getIDs.begin(), getIDs.end(), 0);
    GetSamples(partyIdx, srvs, R[0], ncols[0]-1, getIDs, sample_ids, samples);
    t.setTimePoint("Get samples from R1");
    u64 cursize = samples.mColumns.size();

    // STableReveal(srvs, R[0]);

    getIDs.resize(ncols[1]-1);
    std::iota(getIDs.begin(), getIDs.end(), 0);
    // current weight is w1 * w2; but now we need w1 only
    // for (auto i : getIDs) {std::cout << i << ' ';}std::cout << std::endl;
    R[1].mColumns[ncols[1]-2].mShares = tempweight.mShares;
    // STableReveal(srvs, R[0]);
    // SBMatReveal(srvs, sample_ids);
    GetSamples(partyIdx, srvs, R[1], KID[0].second, ncols[1]-1, getIDs, KID[0].first, sample_ids, samples);
    t.setTimePoint("Get samples from R2");

    // STableReveal(srvs, samples);

    sbMatrix sample_ids_1(samplesize, 64), sample_ids_2(samplesize, 64);
    DivRem(srvs, sample_ids, samples.mColumns[cursize + ncols[1]-2], sample_ids_2, sample_ids_1);
    samples.mColumns.pop_back();
    // SBMatReveal(srvs, sample_ids_1);
    // SBMatReveal(srvs, sample_ids_2);
    t.setTimePoint("Get sample_ids of R3 and R4");

    getIDs.resize(ncols[2]-2);
    std::iota(getIDs.begin(), getIDs.end(), 0);
    GetSamples(partyIdx, srvs, R[2], KID[1].second, ncols[2]-1, getIDs, cursize + KID[1].first, sample_ids_1, samples);
    t.setTimePoint("Get samples from R3");

    getIDs.resize(ncols[3]-2);
    std::iota(getIDs.begin(), getIDs.end(), 0);
    GetSamples(partyIdx, srvs, R[3], KID[2].second, ncols[3]-1, getIDs, cursize + KID[2].first, sample_ids_2, samples);
    t.setTimePoint("Get samples from R4");

    std::cout << t << std::endl;
}