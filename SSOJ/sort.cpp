#include "sort.h"

void ShuffleQuickSort(u64 partyIdx, DBServer& srvs, SharedTable &R, u64 sortkeyid, u64 orderby) {
    // Timer t;
    // t.setTimePoint("start");

    u64 neles = R.rows();

    // STableReveal(srvs, R);

    u64 ncols = R.mColumns.size();
    R.mColumns.resize(ncols + 1);
    R.mColumns[ncols].resize(neles, 64);
    for (auto i=0; i<neles; ++i) {
        R.mColumns[ncols].mShares[0](i) = R.mColumns[ncols].mShares[1](i) = i;
    }

    auto start = clock();
    Permutation perm;
    perm.RandPerm(partyIdx, srvs, R);
    auto end = clock();
    // std::cout << "RandPerm, TIME = " << 1.0 * (end - start) / CLOCKS_PER_SEC << std::endl;

    // t.setTimePoint("rand perm");

    std::vector<std::pair<u64, u64>> intervals = {std::make_pair((u64)0, neles-1)}, newintervals;
    u64 rounds = 0;

    std::vector<u64> indices (neles);
    for (auto i=0; i<neles; ++i) {
        indices[i] = i;
    }

    // t.setTimePoint("start compare");
    while (true) {
        BetaLibrary lib;
        auto circ = LessThan(128);
        Sh3BinaryEvaluator eval;
        sbMatrix compa(neles, 128), compb(neles, 128), compr(neles, 1);

        bool flag = true;
        for (auto i=0; i<neles; ++i) {
            compa.mShares[0](i, 1) = compa.mShares[1](i, 1) = 0;
            compa.mShares[0](i, 0) = compa.mShares[1](i, 0) = i;
            compb.mShares[0](i, 1) = compb.mShares[1](i, 1) = 0;
            compb.mShares[0](i, 0) = compb.mShares[1](i, 0) = 0;
        }
        for (auto inter : intervals) {
            u64 left = inter.first, right = inter.second;
            if (left < right) {
                flag = false;
                for (auto i=left+1; i<=right; ++i) {
                    compa.mShares[0](i, 1) = R.mColumns[sortkeyid].mShares[0]( indices[i] );
                    compa.mShares[1](i, 1) = R.mColumns[sortkeyid].mShares[1]( indices[i] );
                    compa.mShares[0](i, 0) = R.mColumns[ncols].mShares[0]( indices[i] );
                    compa.mShares[1](i, 0) = R.mColumns[ncols].mShares[1]( indices[i] );

                    compb.mShares[0](i, 1) = R.mColumns[sortkeyid].mShares[0]( indices[left] );
                    compb.mShares[1](i, 1) = R.mColumns[sortkeyid].mShares[1]( indices[left] );
                    compb.mShares[0](i, 0) = R.mColumns[ncols].mShares[0]( indices[left] );
                    compb.mShares[1](i, 0) = R.mColumns[ncols].mShares[1]( indices[left] );
                }
            }
        }

        if (flag) {
            break;
        }

        // std::cout << "compare a \n";
        // SBMatReveal(srvs, compa);
        // std::cout << "compare b \n";
        // SBMatReveal(srvs, compb);
        eval.setCir(&circ, neles, srvs.mEnc.mShareGen);
        eval.setInput(0, compa);
        eval.setInput(1, compb);
        eval.asyncEvaluate(srvs.mRt.noDependencies()).get();
        // std::cout << "compare r before\n";
        // for (auto i=0; i<neles; ++i) {
        //     std::cout << compr.mShares[0](i) << ' '<< compr.mShares[1](i) << std::endl;
        // }

        eval.getOutput(0, compr);
        
        // std::cout << "compare r \n";
        // for (auto i=0; i<neles; ++i) {
        //     std::cout << compr.mShares[0](i) << ' '<< compr.mShares[1](i) << std::endl;
        // }

        // SBMatReveal(srvs, compr);
        aby3::i64Matrix out(compr.rows(), compr.i64Cols());
        srvs.mEnc.revealAll(srvs.mRt.noDependencies(), compr, out).get();
        // Sync(partyIdx);

        newintervals.clear();
        for (auto inter : intervals) {
            u64 left = inter.first, right = inter.second;
            // std::cout << left << ' ' << right << "      " << intervals.size() << std::endl;
            if (left < right) {
                // std::cout << "range:  " << left << ' ' << right << std::endl;
                // for (auto i=left+1; i<=right; ++i) {
                //     std::cout << out(i) << ' ';
                // }
                // std::cout << std::endl;
                u64 i = left+1, j = right;
                while (i <= j) {
                    while (i <= j && out(i) == 1) ++i;
                    while (i <= j && out(j) == 0) --j;
                    if (i < j) {
                        std::swap(indices[i], indices[j]);
                        i += 1;
                        j -= 1;
                    }
                }
                i -= 1;
                if (i != left) {
                    std::swap(indices[i], indices[left]);
                }
                // std::cout << " ==> " << left << ' ' << i << ' ' << right << std::endl;
                if (left != i) newintervals.push_back(std::make_pair(left, i-1));
                if (i != right) newintervals.push_back(std::make_pair(i+1, right));
            }
        }

        intervals = newintervals;
        // std::cout << "new intervals : ";
        // for (auto i : newintervals) {
        //     std::cout << i.first << " " << i.second << " , ";
        // std::cout << std::endl;
        // }
        rounds += 1;
        // t.setTimePoint("quicksort round " + std::to_string(rounds));
    }
    // std::cout <<"sort info : " << neles << ' ' << rounds << std::endl;
    
    R.mColumns.pop_back();
    SharedTable temp = R;
    if (orderby == 0) {
        for (auto i=0; i<neles; ++i) {
            for (auto j=0; j<R.mColumns.size(); ++j) {
                R.mColumns[j].mShares[0]( i ) = temp.mColumns[j].mShares[0]( indices[i] );
                R.mColumns[j].mShares[1]( i ) = temp.mColumns[j].mShares[1]( indices[i] );
            }
        }
    } else {
        for (auto i=0; i<neles; ++i) {
            for (auto j=0; j<R.mColumns.size(); ++j) {
                R.mColumns[j].mShares[0]( neles - 1 - i ) = temp.mColumns[j].mShares[0]( indices[i] );
                R.mColumns[j].mShares[1]( neles - 1 - i ) = temp.mColumns[j].mShares[1]( indices[i] );
            }
        }
    }
    // t.setTimePoint("end");
    // std::cout << t << std::endl;
    // STableReveal(srvs, R);
}

void GenPerm(u64 partyIdx, DBServer& srvs, sbMatrix bit, sbMatrix &perm) {
    u64 neles = bit.rows();

    sbMatrix bits(neles, 64), nbits(neles, 64);
    for (auto i=0; i<neles; ++i) {
        bits.mShares[0](i) = bit.mShares[0](i);
        bits.mShares[1](i) = bit.mShares[1](i);
        nbits.mShares[0](i) = bit.mShares[0](i) ^ 1;
        nbits.mShares[1](i) = bit.mShares[1](i) ^ 1;
    }

    PrefixSum(partyIdx, srvs, bits);
    PrefixSum(partyIdx, srvs, nbits);

    // SBMatReveal(srvs, bits); std::cout << std::endl;
    // SBMatReveal(srvs, nbits); std::cout << std::endl;

    sbMatrix bias(neles, 64);
    for (auto i=0; i<neles; ++i) {
        bias.mShares[0](i) = nbits.mShares[0](neles - 1);
        bias.mShares[1](i) = nbits.mShares[1](neles - 1);
    }
    
    BetaLibrary lib;

    auto circ_add = lib.int_int_add(64, 64, 64, aby3::CircuitLibrary::Optimized::Depth);
    auto circ_mux = lib.int_int_multiplex(64);

    Sh3BinaryEvaluator eval_add, eval_mux;

    eval_add.setCir(circ_add, neles, srvs.mEnc.mShareGen);
    eval_add.setInput(0, bits);
    eval_add.setInput(1, bias);
    eval_add.asyncEvaluate(srvs.mRt.noDependencies()).get();

    sbMatrix biasbits(neles, 64);
    eval_add.getOutput(0, biasbits);

    // SBMatReveal(srvs, biasbits); std::cout << std::endl;

    eval_mux.setCir(circ_mux, neles, srvs.mEnc.mShareGen);
    eval_mux.setInput(0, biasbits);
    eval_mux.setInput(1, nbits);
    eval_mux.setInput(2, bit);
    eval_mux.asyncEvaluate(srvs.mRt.noDependencies()).get();

    sbMatrix pos(neles, 64);
    eval_mux.getOutput(0, pos);

    perm.mShares = pos.mShares;
    return;
}

void RadixSort(u64 partyIdx, DBServer& srvs, SharedTable &R, u64 sortkeyid, u64 bitlen) {
    // Timer t;
    // t.setTimePoint("radix sort start");

    Permutation perm;
    perm.RandPerm(partyIdx, srvs, R);
    // t.setTimePoint("  ... random permutation end");

    u64 neles = R.rows();
    SharedTable T;
    T.mColumns.resize(3);
    T.mColumns[0].resize(neles, 64);
    T.mColumns[1].resize(neles, 64);
    T.mColumns[2].resize(neles, 64);

    T.mColumns[0].mShares = R.mColumns[sortkeyid].mShares;
    for (auto i=0; i<neles; ++i) {
        T.mColumns[1].mShares[0](i) = T.mColumns[1].mShares[1](i) = i + 1;
        T.mColumns[2].mShares[0](i) = T.mColumns[2].mShares[1](i) = i + 1;
    }

    for (auto bitIdx = 0; bitIdx < bitlen; ++bitIdx) {
        // std::cout << " ... round " << bitIdx << std::endl;
        sbMatrix bits(neles, 1);
        for (auto i=0; i<neles; ++i) {
            bits.mShares[0](i) = (T.mColumns[0].mShares[0](i) >> bitIdx) & 1;
            bits.mShares[1](i) = (T.mColumns[0].mShares[1](i) >> bitIdx) & 1;
        }
        GenPerm(partyIdx, srvs, bits, T.mColumns[1]);
        perm.SSPerm(partyIdx, srvs, T, 1);
        // STableReveal(srvs, T);
    }

    i64Matrix Cols(T.mColumns[2].rows(), T.mColumns[2].i64Cols());
    srvs.mEnc.revealAll(srvs.mRt.noDependencies(), T.mColumns[2], Cols).get();
    // for (auto i=0; i<neles; ++i) {
    //     std::cout << Cols(i) << ' ';
    // }
    // std::cout << std::endl;

    SharedTable OR;
    OR.mColumns.resize(R.mColumns.size());
    for (auto i=0; i<OR.mColumns.size(); ++i) {
        OR.mColumns[i].resize(neles, 64);
        OR.mColumns[i].mShares = R.mColumns[i].mShares;
        for (auto j=0; j<neles; ++j) {
            R.mColumns[i].mShares[0](j) = OR.mColumns[i].mShares[0]( Cols(j) - 1 );
            R.mColumns[i].mShares[1](j) = OR.mColumns[i].mShares[1]( Cols(j) - 1 );
        }
    }
}