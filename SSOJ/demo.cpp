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

void LoadData(std::string filepath, std::vector< std::vector<uint64_t> > &table) {
    // std::cout << filepath << std::endl;
    freopen(filepath.c_str(), "r", stdin);
    uint64_t val;
    char ch;
    std::vector<uint64_t> tuple;
    while (scanf("%llu%c", &val, &ch) != EOF) {
        tuple.push_back(val);
        if (ch == '\n' || ch == '\r') {
            table.push_back(tuple);
            tuple.clear();
        }
        // std::cout << val << ' ' << tuple.size() << std::endl;
    }
    // std::cout << table.size() << std::endl;
    return;
}

std::pair<double, double> Line2(u64 partyIdx, std::string filepath, u64 nattrs, u64 samplesize) {
    auto start = clock();
    IOService ios;
    DBServer srvs;
    DBSvrSetup(partyIdx, ios, srvs);

    std::vector<ColumnInfo> graphInfo;
    if (nattrs == 3) {
        graphInfo = { ColumnInfo{ "src", TypeID::IntID, 64 }, ColumnInfo{ "dst", TypeID::IntID, 64 }, ColumnInfo{ "rating", TypeID::IntID, 64 }, ColumnInfo{ "weight", TypeID::IntID, 64 }, ColumnInfo{ "sid", TypeID::IntID, 64 }};
    } else {
        graphInfo = { ColumnInfo{ "src", TypeID::IntID, 64 }, ColumnInfo{ "dst", TypeID::IntID, 64 }, ColumnInfo{ "weight", TypeID::IntID, 64 }, ColumnInfo{ "sid", TypeID::IntID, 64 }};
    }
    std::vector<std::vector<u64>> raw_graph;
    LoadData("../data/" + filepath, raw_graph);
    u64 nrows = raw_graph.size();
    Table graph(nrows, graphInfo);
    for (auto i=0; i<nrows; ++i) {
        for (auto j=0; j<nattrs; ++j) {
            graph.mColumns[j].mData(i, 0) = raw_graph[i][j];
        }
        graph.mColumns[nattrs].mData(i, 0) = 1;
        graph.mColumns[nattrs + 1].mData(i, 0) = 0;
    }

    std::vector<SharedTable> R(2);
    if (partyIdx == 0) {
        R[0] = srvs.localInput(graph);
        R[1] = srvs.localInput(graph);
    } else {
        R[0] = srvs.remoteInput(0);
        R[1] = srvs.remoteInput(0);
    }

    SharedTable samples;
    SOBJ(partyIdx, srvs, R[0], 1, R[1], 0, samples, samplesize);
    auto end = clock();
    
    std::cerr << "time cost = " << 1.0 * (end - start) / CLOCKS_PER_SEC << std::endl;
    std::cerr << "comm cost = " << (srvs.mRt.mComm.mNext.getTotalDataSent() + srvs.mRt.mComm.mPrev.getTotalDataSent() + srvs.mRt.mComm.mNext.getTotalDataRecv() + srvs.mRt.mComm.mPrev.getTotalDataRecv()) / 1024.0 / 1024.0 << std::endl;

    // STableReveal(srvs, samples);

    return std::make_pair(1.0 * (end - start) / CLOCKS_PER_SEC, (srvs.mRt.mComm.mNext.getTotalDataSent() + srvs.mRt.mComm.mPrev.getTotalDataSent() + srvs.mRt.mComm.mNext.getTotalDataRecv() + srvs.mRt.mComm.mPrev.getTotalDataRecv()) / 1024.0 / 1024.0);
}

std::pair<double, double> Line3(u64 partyIdx, std::string filepath, u64 nattrs, u64 samplesize) {
    auto start = clock();
    IOService ios;
    DBServer srvs;
    DBSvrSetup(partyIdx, ios, srvs);

    std::vector<ColumnInfo> graphInfo;
    if (nattrs == 3) {
        graphInfo = { ColumnInfo{ "src", TypeID::IntID, 64 }, ColumnInfo{ "dst", TypeID::IntID, 64 }, ColumnInfo{ "rating", TypeID::IntID, 64 }, ColumnInfo{ "weight", TypeID::IntID, 64 }, ColumnInfo{ "sid", TypeID::IntID, 64 }};
    } else {
        graphInfo = { ColumnInfo{ "src", TypeID::IntID, 64 }, ColumnInfo{ "dst", TypeID::IntID, 64 }, ColumnInfo{ "weight", TypeID::IntID, 64 }, ColumnInfo{ "sid", TypeID::IntID, 64 }};
    }
    std::vector<std::vector<u64>> raw_graph;
    LoadData("../data/" + filepath, raw_graph);
    u64 nrows = raw_graph.size();
    Table graph(nrows, graphInfo);
    for (auto i=0; i<nrows; ++i) {
        for (auto j=0; j<nattrs; ++j) {
            graph.mColumns[j].mData(i, 0) = raw_graph[i][j];
        }
        graph.mColumns[nattrs].mData(i, 0) = 1;
        graph.mColumns[nattrs + 1].mData(i, 0) = 0;
    }
    std::vector<SharedTable> R(3);
    if (partyIdx == 0) {
        R[0] = srvs.localInput(graph);
        R[1] = srvs.localInput(graph);
        R[2] = srvs.localInput(graph);
    } else {
        R[0] = srvs.remoteInput(0);
        R[1] = srvs.remoteInput(0);
        R[2] = srvs.remoteInput(0);
    }

    SharedTable samples;
    SOLJ(partyIdx, srvs, R, {{1, 0}, {1, 0}}, samples, samplesize);
    auto end = clock();
    
    std::cerr << "time cost = " << 1.0 * (end - start) / CLOCKS_PER_SEC << std::endl;
    std::cerr << "comm cost = " << (srvs.mRt.mComm.mNext.getTotalDataSent() + srvs.mRt.mComm.mPrev.getTotalDataSent() + srvs.mRt.mComm.mNext.getTotalDataRecv() + srvs.mRt.mComm.mPrev.getTotalDataRecv()) / 1024.0 / 1024.0 << std::endl;

    return std::make_pair(1.0 * (end - start) / CLOCKS_PER_SEC, (srvs.mRt.mComm.mNext.getTotalDataSent() + srvs.mRt.mComm.mPrev.getTotalDataSent() + srvs.mRt.mComm.mNext.getTotalDataRecv() + srvs.mRt.mComm.mPrev.getTotalDataRecv()) / 1024.0 / 1024.0);
}

std::pair<double, double> Line4(u64 partyIdx, std::string filepath, u64 nattrs, u64 samplesize) {
    auto start = clock();
    IOService ios;
    DBServer srvs;
    DBSvrSetup(partyIdx, ios, srvs);

    std::vector<ColumnInfo> graphInfo;
    if (nattrs == 3) {
        graphInfo = { ColumnInfo{ "src", TypeID::IntID, 64 }, ColumnInfo{ "dst", TypeID::IntID, 64 }, ColumnInfo{ "rating", TypeID::IntID, 64 }, ColumnInfo{ "weight", TypeID::IntID, 64 }, ColumnInfo{ "sid", TypeID::IntID, 64 }};
    } else {
        graphInfo = { ColumnInfo{ "src", TypeID::IntID, 64 }, ColumnInfo{ "dst", TypeID::IntID, 64 }, ColumnInfo{ "weight", TypeID::IntID, 64 }, ColumnInfo{ "sid", TypeID::IntID, 64 }};
    }
    std::vector<std::vector<u64>> raw_graph;
    LoadData("../data/" + filepath, raw_graph);
    u64 nrows = raw_graph.size();
    Table graph(nrows, graphInfo);
    for (auto i=0; i<nrows; ++i) {
        for (auto j=0; j<nattrs; ++j) {
            graph.mColumns[j].mData(i, 0) = raw_graph[i][j];
        }
        graph.mColumns[nattrs].mData(i, 0) = 1;
        graph.mColumns[nattrs + 1].mData(i, 0) = 0;
    }
    std::vector<SharedTable> R(4);
    if (partyIdx == 0) {
        R[0] = srvs.localInput(graph);
        R[1] = srvs.localInput(graph);
        R[2] = srvs.localInput(graph);
        R[3] = srvs.localInput(graph);
    } else {
        R[0] = srvs.remoteInput(0);
        R[1] = srvs.remoteInput(0);
        R[2] = srvs.remoteInput(0);
        R[3] = srvs.remoteInput(0);
    }

    SharedTable samples;
    SOLJ(partyIdx, srvs, R, {{1, 0}, {1, 0}, {1, 0}}, samples, samplesize);
    auto end = clock();
    
    std::cerr << "time cost = " << 1.0 * (end - start) / CLOCKS_PER_SEC << std::endl;
    std::cerr << "comm cost = " << (srvs.mRt.mComm.mNext.getTotalDataSent() + srvs.mRt.mComm.mPrev.getTotalDataSent() + srvs.mRt.mComm.mNext.getTotalDataRecv() + srvs.mRt.mComm.mPrev.getTotalDataRecv()) / 1024.0 / 1024.0 << std::endl;

    return std::make_pair(1.0 * (end - start) / CLOCKS_PER_SEC, (srvs.mRt.mComm.mNext.getTotalDataSent() + srvs.mRt.mComm.mPrev.getTotalDataSent() + srvs.mRt.mComm.mNext.getTotalDataRecv() + srvs.mRt.mComm.mPrev.getTotalDataRecv()) / 1024.0 / 1024.0);
}

std::pair<double, double> Tree(u64 partyIdx, std::string filepath, u64 nattrs, u64 samplesize) {
    auto start = clock();
    IOService ios;
    DBServer srvs;
    DBSvrSetup(partyIdx, ios, srvs);

    std::vector<ColumnInfo> graphInfo;
    if (nattrs == 3) {
        graphInfo = { ColumnInfo{ "src", TypeID::IntID, 64 }, ColumnInfo{ "dst", TypeID::IntID, 64 }, ColumnInfo{ "rating", TypeID::IntID, 64 }, ColumnInfo{ "weight", TypeID::IntID, 64 }, ColumnInfo{ "sid", TypeID::IntID, 64 }};
    } else {
        graphInfo = { ColumnInfo{ "src", TypeID::IntID, 64 }, ColumnInfo{ "dst", TypeID::IntID, 64 }, ColumnInfo{ "weight", TypeID::IntID, 64 }, ColumnInfo{ "sid", TypeID::IntID, 64 }};
    }
    std::vector<std::vector<u64>> raw_graph;
    LoadData("../data/" + filepath, raw_graph);
    u64 nrows = raw_graph.size();
    Table graph(nrows, graphInfo);
    for (auto i=0; i<nrows; ++i) {
        for (auto j=0; j<nattrs; ++j) {
            graph.mColumns[j].mData(i, 0) = raw_graph[i][j];
        }
        graph.mColumns[nattrs].mData(i, 0) = 1;
        graph.mColumns[nattrs + 1].mData(i, 0) = 0;
    }
    std::vector<SharedTable> R(3);
    if (partyIdx == 0) {
        R[0] = srvs.localInput(graph);
        R[1] = srvs.localInput(graph);
        R[2] = srvs.localInput(graph);
    } else {
        R[0] = srvs.remoteInput(0);
        R[1] = srvs.remoteInput(0);
        R[2] = srvs.remoteInput(0);
    }

    SharedTable samples;
    SOTreeJ(partyIdx, srvs, R, {{0, 0}, {0, 0}}, samples, samplesize);

    auto end = clock();   
    std::cerr << "time cost = " << 1.0 * (end - start) / CLOCKS_PER_SEC << std::endl;
    std::cerr << "comm cost = " << (srvs.mRt.mComm.mNext.getTotalDataSent() + srvs.mRt.mComm.mPrev.getTotalDataSent() + srvs.mRt.mComm.mNext.getTotalDataRecv() + srvs.mRt.mComm.mPrev.getTotalDataRecv()) / 1024.0 / 1024.0 << std::endl;

    return std::make_pair(1.0 * (end - start) / CLOCKS_PER_SEC, (srvs.mRt.mComm.mNext.getTotalDataSent() + srvs.mRt.mComm.mPrev.getTotalDataSent() + srvs.mRt.mComm.mNext.getTotalDataRecv() + srvs.mRt.mComm.mPrev.getTotalDataRecv()) / 1024.0 / 1024.0);
}


std::pair<double, double> Star(u64 partyIdx, std::string filepath, u64 nattrs, u64 samplesize) {
    auto start = clock();
    IOService ios;
    DBServer srvs;
    DBSvrSetup(partyIdx, ios, srvs);

    std::vector<ColumnInfo> graphInfo;
    if (nattrs == 3) {
        graphInfo = { ColumnInfo{ "src", TypeID::IntID, 64 }, ColumnInfo{ "dst", TypeID::IntID, 64 }, ColumnInfo{ "rating", TypeID::IntID, 64 }, ColumnInfo{ "weight", TypeID::IntID, 64 }, ColumnInfo{ "sid", TypeID::IntID, 64 }};
    } else {
        graphInfo = { ColumnInfo{ "src", TypeID::IntID, 64 }, ColumnInfo{ "dst", TypeID::IntID, 64 }, ColumnInfo{ "weight", TypeID::IntID, 64 }, ColumnInfo{ "sid", TypeID::IntID, 64 }};
    }
    std::vector<std::vector<u64>> raw_graph;
    LoadData("../data/" + filepath, raw_graph);
    u64 nrows = raw_graph.size();
    Table graph(nrows, graphInfo);
    for (auto i=0; i<nrows; ++i) {
        for (auto j=0; j<nattrs; ++j) {
            graph.mColumns[j].mData(i, 0) = raw_graph[i][j];
        }
        graph.mColumns[nattrs].mData(i, 0) = 1;
        graph.mColumns[nattrs + 1].mData(i, 0) = 0;
    }
    std::vector<SharedTable> R(4);
    if (partyIdx == 0) {
        R[0] = srvs.localInput(graph);
        R[1] = srvs.localInput(graph);
        R[2] = srvs.localInput(graph);
        R[3] = srvs.localInput(graph);
    } else {
        R[0] = srvs.remoteInput(0);
        R[1] = srvs.remoteInput(0);
        R[2] = srvs.remoteInput(0);
        R[3] = srvs.remoteInput(0);
    }

    SharedTable samples;
    SOStarJ(partyIdx, srvs, R, {{1, 0}, {1, 0}, {1, 0}}, samples, samplesize);
    auto end = clock();
 
    std::cerr << "time cost = " << 1.0 * (end - start) / CLOCKS_PER_SEC << std::endl;
    std::cerr << "comm cost = " << (srvs.mRt.mComm.mNext.getTotalDataSent() + srvs.mRt.mComm.mPrev.getTotalDataSent() + srvs.mRt.mComm.mNext.getTotalDataRecv() + srvs.mRt.mComm.mPrev.getTotalDataRecv()) / 1024.0 / 1024.0 << std::endl;

    return std::make_pair(1.0 * (end - start) / CLOCKS_PER_SEC, (srvs.mRt.mComm.mNext.getTotalDataSent() + srvs.mRt.mComm.mPrev.getTotalDataSent() + srvs.mRt.mComm.mNext.getTotalDataRecv() + srvs.mRt.mComm.mPrev.getTotalDataRecv()) / 1024.0 / 1024.0);
}

int main(int argc, char** argv) {
    if (argc == 0) return 0;
    u64 partyIdx = (argv[1][0] - '0');
    std::string query = argv[2];
    u64 samplesize = std::stoi(argv[3]);

    std::string filepath = "bitcoinalpha.csv"; 
    u64 nattrs = 2;

    if (query == "line2") {
        Line2(partyIdx, filepath, nattrs, samplesize);
    } else if (query == "line3") {
        Line3(partyIdx, filepath, nattrs, samplesize);
    } else if (query == "line4") {
        Line4(partyIdx, filepath, nattrs, samplesize);
    } else if (query == "tree") {
        Tree(partyIdx, filepath, nattrs, samplesize);
    } else if (query == "star") {
        Star(partyIdx, filepath, nattrs, samplesize);
    }
    return 0;
}