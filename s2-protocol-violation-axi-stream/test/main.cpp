#include <stdlib.h>
#include <climits>
#include <iostream>
#include <stdio.h>
#include <cassert>
#include <verilated_fst_c.h>
#include <verilated.h>
#include <queue>
#include <map>
#include <tuple>
#include <exception>
#include <csetjmp>
#include <csignal>

#include "Vtestbench.h"

using namespace std;


jmp_buf jmp_env;
void sig_handler(int signum) {
    longjmp(jmp_env, 1);
}

const uint64_t psc = 2500; // 2500 ps per cycle
const uint64_t pst = 1250; // 1250 ps per tick (half cycle)
uint64_t timestamp = 0;
double sc_time_stamp() {
    return timestamp;
}
void sc_time_step() {
    timestamp += pst;
}

int main(int argc, char **argv) {
    Verilated::errorLimit(INT_MAX);
    Verilated::commandArgs(argc, argv);
    Vtestbench *tb = new Vtestbench;

    Verilated::traceEverOn(true);
    VerilatedFstC *trace = new VerilatedFstC;
    tb->trace(trace, 99);
    string waveform = string(argv[0])+".fst";
    trace->open(waveform.c_str());

    if (setjmp(jmp_env) == 0) {
        signal(SIGABRT, &sig_handler);
        signal(SIGINT, &sig_handler);
    } else {
        goto save_trace_and_exit;
    }

    // Start with clock signal being 0 to capture initial state
    tb->clock = 0;
    tb->eval();
    trace->dump(static_cast<vluint64_t>(timestamp));
    sc_time_step();

    while (!Verilated::gotFinish() && tb->genclock) {
        tb->clock = 1;
        tb->eval();
        trace->dump(static_cast<vluint64_t>(timestamp));
        sc_time_step();

        tb->clock = 0;
        tb->eval();
        trace->dump(static_cast<vluint64_t>(timestamp));
        sc_time_step();
    }

save_trace_and_exit:

    trace->flush();
    trace->close();

    fprintf(stderr, "%d assertion violation(s); waveform written to %s\n",
            Verilated::errorCount(), waveform.c_str());

    exit(EXIT_SUCCESS);
}
