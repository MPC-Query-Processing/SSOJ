# SSOJ on MP-SPDZ

We also implement SSOJ on the [MP-SPDZ](https://github.com/data61/MP-SPDZ) framework, which supports various MPC protocols across multiple security models. We evaluated two-/three-/four-party settings under semi-honest and malicious adversaries, assuming at most one corrupted party. 

## Install MP-SPDZ 

See details in [TL;DR (Source from GitHub)](https://github.com/data61/MP-SPDZ?tab=readme-ov-file#tldr-source-from-github).

1. Clone the MP-SPDZ repository from GitHub
2. Install dependencies & build
3. Run the tutorial

## Compily SSOJ and Execute

1. Download source files `[SSOJ / L2 / L3 / L4 / star / tree].mpc` into directory `Programs/Source/`
2. Download [`BitcoinAlpha`](https://snap.stanford.edu/data/soc-sign-bitcoin-alpha.html) dataset into directory `data/`
3. Compile the 'file'.mpc function (<64/128> represents the bit-length).
```
./compile.py -R <64/128> 'file'
```
4. Compile the virtual machine and generate the necessary certificates and key
```
make -j 8 'Program'.x
Scripts/setup-ssl.sh 'n'
```

| Program              | # parties | Malicious | Script |
| :----------------    | :------:  | :-------: | :----- |
|semi2k-party.x|2|N|semi2k.sh|
|spdz2k-party.x|2|Y|spdz2k.sh|
|replicated-ring-party.x|3|N|ring.sh|
|ps-rep-ring-party.x|3|Y|ps-rep-ring.sh|
|rep4-ring-party.x|4|Y|	rep4-ring.sh|

If you want to measure the online costs only, find the section [Online-only benchmarking](https://github.com/data61/MP-SPDZ?tab=readme-ov-file#online-only-benchmarking).

Try more virutal machines and compile them in MP-SPDZ ([models_list_1](https://github.com/data61/MP-SPDZ?tab=readme-ov-file#honest-majority),[models_list_2](https://github.com/data61/MP-SPDZ?tab=readme-ov-file#dishonest-majority)).

5. Run the code for SSOJ
```
Scripts/'Script'.sh 'file'
```

## Example
Run `Line-2` sample in the semi-honest three server with honest-majority model.
```
> ./compile.py -R 64 L2
> make -j 8 replicated-ring-party.x
> Scripts/setup-ssl.sh 3
> Scripts/setup-online.sh
> Scripts/ring.sh L2
Running /Users/yiqi/Github/MP-SPDZ/Scripts/../replicated-ring-party.x 0 L2 -pn 12373 -h localhost
Running /Users/yiqi/Github/MP-SPDZ/Scripts/../replicated-ring-party.x 1 L2 -pn 12373 -h localhost
Running /Users/yiqi/Github/MP-SPDZ/Scripts/../replicated-ring-party.x 2 L2 -pn 12373 -h localhost
Trying to run 64-bit computation
The following benchmarks are including preprocessing (offline phase).
Time = 5.27349 seconds
Data sent = 996.979 MB in ~5076 rounds (party 0 only; use '-v' for more details)
Global data sent = 2990.94 MB (all parties)
This program might benefit from some protocol options.
Consider adding the following at the beginning of your code:
	program.use_split(3)
```