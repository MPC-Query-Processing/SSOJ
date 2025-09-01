#pragma once

#include <iostream>
#include <vector>

#include "PrefixSumCircuit.h"
#include "Permutation.h"
#include "SingleRelationOperator.h"
#include "sort.h"

using namespace oc;
using namespace aby3;

// For each relation, we have two extra attributes
// weight : denotes the total degree of tuples in each join tree
// start_id : denotes the prefix sum of weight

u64 GetStartID(u64 partyIdx, DBServer& srvs, SharedTable &R, u64 WID, u64 SID);
void GetStartID(u64 partyIdx, DBServer& srvs, SharedTable &R, u64 KeyID, u64 WID, u64 SID);
void UpdateWeight(u64 partyIdx, DBServer& srvs, SharedTable &R, u64 RKeyID, u64 RWID, SharedTable S, u64 SKeyID, u64 SWID, sbMatrix* tempweight = nullptr);
void GetSamples(u64 partyIdx, DBServer& srvs, SharedTable R, u64 RSID, std::vector<u64> getIDs, sbMatrix &pick_ids, SharedTable &S);
void GetSamples(u64 partyIdx, DBServer& srvs, SharedTable R, u64 RKID, u64 RSID, std::vector<u64> getIDs, u64 key_id, sbMatrix &pick_ids, SharedTable &S);

// sample over binary join --- R JOIN S on R.RKID = S.SKID
void SOBJ(u64 partyIdx, DBServer& srvs, SharedTable R, u64 RKID, SharedTable S, u64 SKID, SharedTable &samples, u64 samplesize);

// sample over line join --- R1 JOIN R2 JOIN ... JOIN Rm on R1.(KID1.first) = R2.(KID1.second) AND ...
void SOLJ(u64 partyIdx, DBServer& srvs, std::vector<SharedTable> R, std::vector<std::pair<u64, u64>> KID, SharedTable &samples, u64 samplesize);


BetaCircuit greaterThanEq(u64 aSize, u64 bSize);
BetaCircuit subtract(u64 aSize, u64 bSize, u64 cSize);
BetaCircuit uint_uint_div_rem(u64 aSize, u64 bSize, u64 cSize, u64 dSize);
void DivRem(DBServer& srvs, sbMatrix a, sbMatrix b, sbMatrix &c, sbMatrix &d);

// sample over (three-way) tree join --- R1 JOIN R2 JOIN R3 on R1.K1 = R2.Key AND R1.K2 = R3.Key
// R.SOURCE as node1, R.TARGET as node2, S.TARGET as node3, T.TARGET as node4
/*
select count(*)
from bitcoinalpha R, bitcoinalpha S, bitcoinalpha T
where R.SOURCE = S.SOURCE and R.SOURCE = T.SOURCE;
*/
void SOTreeJ(u64 partyIdx, DBServer& srvs, std::vector<SharedTable> R, std::vector<std::pair<u64, u64>> KID, SharedTable &samples, u64 samplesize);

/*
select count(*)
from bitcoinalpha R, bitcoinalpha S, bitcoinalpha T, bitcoinalpha U
where R.TARGET = S.SOURCE and S.TARGET = T.SOURCE and S.TARGET = U.SOURCE;
*/
/*
select sum(c*c)
from bitcoinalpha R,
(select S.SOURCE as SOURCE, S.TARGET as TARGET, count(*) as c
from bitcoinalpha S, bitcoinalpha T
where S.TARGET = T.SOURCE
group by S.SOURCE, S.TARGET) AS tempS
where R.TARGET = tempS.SOURCE;
*/
void SOStarJ(u64 partyIdx, DBServer& srvs, std::vector<SharedTable> R, std::vector<std::pair<u64, u64>> KID, SharedTable &samples, u64 samplesize);
