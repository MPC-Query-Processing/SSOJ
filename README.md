# SSOJ: Secure Sampling Over Joins

We provide **SSOJ**: a semi-honest three-party honest majority implementation of "Secure Multi-Party Sampling over Joins" using the [ABY3](https://github.com/ladnir/aby3) framework.

We also provide **SSOJ** using the [MP-SPDZ](https://github.com/MPC-Query-Processing/SSOJ/tree/main/MPDZ-SSOJ) framework.

## Installation

Please refer to `README-aby3.md` for building dependencies.
After download the project and enter the directory, type the following command lines to build the project
```
python3 build.py --setup
python3 build.py 
```

Our codes are in `/SSOJ` directory.

## Queries

Please refer to `queries.md` for all queries and plans.

## Datasets

Please download the dataset from [SNAP](http://snap.stanford.edu/data/index.html) and store in `/data`.

## Execution

For a simple demo, please open three terminals and execute
```
cd bin 
./demo [role] [type] [size]
```
`[role = 0/1/2]` represents the role of three servers;

`[type = line2/line3/line4/tree/star]` chooses the query type;

`[size]` gives the sample size.

See an example of sampling `1024` tuples from `line2` query of `bitcoinalpha` dataset.
```
[Terminal 1]              |[Terminal 2]           |[Terminal 3]           
./demo 0 line2 1024       |./demo 1 line2 1024    |./demo 2 line2 1024
```

And the output (of server 0) is
```
join size = 1256332
Label                  Time (ms)  diff (ms)
__________________________________
U1                        1293.2   1293.152  **********
Get samples from R        1971.2    678.061  *********
Get samples from S        2586.4    615.195  *********

time cost = 2.95837
comm cost = 441.23
...
```

And the time(s)/communication(MB) costs of server 1 & 2 are:
```
[Server 1]
time cost = 3.09995
comm cost = 463.982

[Server 2]
time cost = 3.10386
comm cost = 456.398
```