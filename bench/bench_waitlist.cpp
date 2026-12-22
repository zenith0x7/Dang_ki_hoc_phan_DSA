#include <iostream>
#include <string>
#include <vector>

#include "bench_data_gen.h"
#include "dsa/Waitlist.h"

using namespace std;
using namespace dsa;

namespace bench {

static int timViTriVector(const vector<WaitListEntry>& v, const string& maSV) {
    for (size_t i = 0; i < v.size(); i++) {
        if (v[i].student_id == maSV) return (int)i;
    }
    return -1;
}

void runBenchWaitlist() {
    printSectionBanner("WAITLIST BENCHMARK (Pool DLL + HashTable vs Vector, us/op)");

    int dsQuyMo[2] = {10000, 100000};
    for (int k = 0; k < 2; k++) {
        int m = dsQuyMo[k];
        int soThaoTac = (m >= 100000) ? 150 : 400;

        vector<double> mauPushWl, mauPushVec;
        vector<double> mauPopWl, mauPopVec;
        vector<double> mauRemWl, mauRemVec;
        vector<double> mauRankMidWl, mauRankMidVec;
        bool hopLe = true;

        for (int rep = 0; rep < 5; rep++) {
            Waitlist wl;
            wl.reserve((size_t)(m + 500));
            vector<WaitListEntry> vec;
            vec.reserve((size_t)(m + 500));

            for (int i = 0; i < m; i++) {
                string sid = "SV" + padNum(i, 8);
                wl.wlPushBack(sid, i + 1, "T0");
                WaitListEntry e;
                e.student_id = sid;
                e.seq_no = i + 1;
                e.timestamp = "T0";
                vec.push_back(e);
            }

            string maGiua = "SV" + padNum(m / 2, 8);
            double r0 = nowUs();
            int hangWl = wl.wlRank(maGiua);
            double r1 = nowUs();
            int hangVec = timViTriVector(vec, maGiua) + 1;
            double r2 = nowUs();
            if (hangWl != hangVec) hopLe = false;
            mauRankMidWl.push_back(r1 - r0);
            mauRankMidVec.push_back(r2 - r1);

            // Rut giua hang cho
            double m0 = nowUs();
            for (int j = 0; j < soThaoTac; j++) {
                string canXoa = "SV" + padNum(m / 4 + j * 2, 8);
                wl.wlRemove(canXoa);
            }
            double m1 = nowUs();
            for (int j = 0; j < soThaoTac; j++) {
                string canXoa = "SV" + padNum(m / 4 + j * 2, 8);
                int pos = timViTriVector(vec, canXoa);
                if (pos >= 0) vec.erase(vec.begin() + pos);
            }
            double m2 = nowUs();
            mauRemWl.push_back((m1 - m0) / soThaoTac);
            mauRemVec.push_back((m2 - m1) / soThaoTac);

            // Don dau hang cho
            WaitListEntry layRa;
            double p0 = nowUs();
            for (int j = 0; j < soThaoTac; j++) {
                wl.wlPopFront(layRa);
            }
            double p1 = nowUs();
            for (int j = 0; j < soThaoTac; j++) {
                vec.erase(vec.begin());
            }
            double p2 = nowUs();
            mauPopWl.push_back((p1 - p0) / soThaoTac);
            mauPopVec.push_back((p2 - p1) / soThaoTac);

            // Them cuoi co kiem trung ma
            int soThem = 300;
            double a0 = nowUs();
            for (int j = 0; j < soThem; j++) {
                wl.wlPushBack("NEW" + padNum(j, 6), m + j + 1, "T1");
            }
            double a1 = nowUs();
            for (int j = 0; j < soThem; j++) {
                string sid = "NEW" + padNum(j, 6);
                if (timViTriVector(vec, sid) < 0) {
                    WaitListEntry e;
                    e.student_id = sid;
                    e.seq_no = m + j + 1;
                    e.timestamp = "T1";
                    vec.push_back(e);
                }
            }
            double a2 = nowUs();
            mauPushWl.push_back((a1 - a0) / soThem);
            mauPushVec.push_back((a2 - a1) / soThem);

            if (!wl.wlCheck() || (size_t)wl.size() != vec.size()) hopLe = false;
            g_sink += vec.size();
        }

        Stats stPushWl = calcStats(mauPushWl);
        Stats stPushVec = calcStats(mauPushVec);
        Stats stPopWl = calcStats(mauPopWl);
        Stats stPopVec = calcStats(mauPopVec);
        Stats stRemWl = calcStats(mauRemWl);
        Stats stRemVec = calcStats(mauRemVec);
        Stats stRankWl = calcStats(mauRankMidWl);
        Stats stRankVec = calcStats(mauRankMidVec);

        cout << "\nN = " << m << "\n";
        cout << "Ordering correctness: " << (hopLe ? "PASS" : "FAIL") << "\n\n";
        printTableHeader("us");
        printTableRow("PushBack   - Waitlist", stPushWl, 3);
        printTableRow("PushBack   - Vector", stPushVec, 3);
        printTableRow("PopFront   - Waitlist", stPopWl, 3);
        printTableRow("PopFront   - Vector", stPopVec, 3);
        printTableRow("RemoveMid  - Waitlist", stRemWl, 3);
        printTableRow("RemoveMid  - Vector", stRemVec, 3);
        printTableRow("Rank(mid)  - Waitlist", stRankWl, 2);
        printTableRow("Rank(mid)  - Vector", stRankVec, 2);

        emit("waitlist", "push_back_wl", m, stPushWl.medUs);
        emit("waitlist", "push_back_vector", m, stPushVec.medUs);
        emit("waitlist", "pop_front_wl", m, stPopWl.medUs);
        emit("waitlist", "pop_front_vector", m, stPopVec.medUs);
        emit("waitlist", "remove_mid_wl", m, stRemWl.medUs);
        emit("waitlist", "remove_mid_vector", m, stRemVec.medUs);
        emit("waitlist", "rank_mid_wl", m, stRankWl.medUs);
        emit("waitlist", "rank_mid_vector", m, stRankVec.medUs);
        if (!hopLe) emit("waitlist", "wlCheck_MISMATCH", m, 0);
    }
}

}  // namespace bench
