# Queries

We tried 5 different join workloads for the experiments.
Below are the queries and sample plans: 
### Line-2
```sql
SELECT R.src, R.dst, S.dst
  FROM graph R, graph S
 WHERE R.dst = S.src;
```
*SSOJ Plan* 
* [U1] UpdateWeight(R, S)
* [S1] TakeSample(R)
* [S2] TakeSample(S)
### Line-3
```sql
SELECT R.src, R.dst, S.dst, T.dst
  FROM graph R, graph S, graph T
 WHERE R.dst = S.src
   AND S.dst = T.src;
```
*SSOJ Plan* 
* [U1] UpdateWeight(S, T)
* [U2] UpdateWeight(R, S)
* [S1] TakeSample(R)
* [S2] TakeSample(S)
* [S3] TakeSample(T)
### Line-4
```sql
SELECT R.src, R.dst, S.dst, T.dst, U.dst
  FROM graph R, graph S, graph T, graph U
 WHERE R.dst = S.src
   AND S.dst = T.src
   AND T.dst = U.src;
```
*SSOJ Plan* 
* [U1] UpdateWeight(T, U)
* [U2] UpdateWeight(S, T)
* [U3] UpdateWeight(R, S)
* [S1] TakeSample(R)
* [S2] TakeSample(S)
* [S3] TakeSample(T)
* [S4] TakeSample(U)
### Tree
```sql
SELECT R.src, R.dst, S.dst, T.dst
  FROM graph R, graph S, graph T
 WHERE R.src = S.src
   AND R.src = T.src;
```
*SSOJ Plan* 
* [U1] UpdateWeight(R, S)
* [U2] UpdateWeight(R, T)
* [S1] TakeSample(R)
* [S2] TakeSample(S)
* [S3] TakeSample(T)
### Star
```sql
SELECT R.src, R.dst, S.dst, T.dst, U.dst
  FROM graph R, graph S, graph T, graph U
 WHERE R.dst = S.src
   AND S.dst = T.src
   AND S.dst = U.src;
```
* [U1] UpdateWeight(S, T)
* [U2] UpdateWeight(S, U)
* [U3] UpdateWeight(R, S)
* [S1] TakeSample(R)
* [S2] TakeSample(S)
* [S3] TakeSample(T)
* [S4] TakeSample(U)