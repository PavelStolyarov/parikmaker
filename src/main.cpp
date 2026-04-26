#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <iostream>
#include <vector>
#include <future>
#include <numeric>
#include <fstream>
#include <string>
#include <thread>
#include <iomanip>

#include "simulation.hpp"
#include "threadpool.hpp"

#include "json.hpp"
using json = nlohmann::json;


constexpr int RUNS    =  30; // прогонов на каждую комбинацию
constexpr int t_serve =  15; // минут на стрижку
constexpr int T_total = 480; // минут в рабочем дне

int main() {
    std::vector<int>    K_values = { 1, 2, 3, 4, 5 };
    std::vector<int>    N_values = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10 };
    std::vector<double> P_values = { 0.1, 0.2, 0.3, 0.4, 0.5 };

    size_t total = K_values.size() * N_values.size() * P_values.size();
    std::cout << "Total combinations: " << total << "\n"; // 275
    std::cout << "Total simulations:  " << total * RUNS << "\n"; // 8250

    size_t numThreads = std::thread::hardware_concurrency();
    if (numThreads == 0) numThreads = 4;
    std::cout << "Using " << numThreads << " threads\n\n";
    ThreadPool pool(numThreads);

    
    struct Experiment {
        SimParams params;
        std::vector<std::future<SimResult>> futures;
    };

    std::vector<Experiment> experiments;
    experiments.reserve(total);

    unsigned int seedCounter = 42;

    for (int K : K_values) {
        for (int N : N_values) {
            for (double P : P_values) {
                SimParams params{ K, N, P, t_serve, T_total };

                Experiment exp;
                exp.params = params;
                exp.futures.reserve(RUNS);

                for (int run = 0; run < RUNS; ++run) {
                    unsigned int seed = seedCounter++;
                    exp.futures.push_back(
                        pool.submit(runSimulation, params, seed)
                    );
                }

                experiments.push_back(std::move(exp));
            }
        }
    }

    std::cout << "All tasks submitted. Waiting for results...\n";

    json output;
    output["experiments"] = json::array();

    int done = 0;
    for (auto& exp : experiments) {
        std::vector<SimResult> results;
        results.reserve(RUNS);

        for (auto& fut : exp.futures) {
            results.push_back(fut.get());
        }

        SimResult avg = averageResults(results);

        json entry;
        entry["K"]         = exp.params.K;
        entry["N"]         = exp.params.N;
        entry["P"]         = exp.params.P;
        entry["Q_avg"]     = std::round(avg.Q * 100) / 100;
        entry["Qloss_avg"] = std::round(avg.Qloss * 100) / 100;
        entry["rho_avg"]   = std::round(avg.rho * 10000) / 10000;
        entry["L_avg"]     = std::round(avg.L * 100) / 100;
        output["experiments"].push_back(entry);

        ++done;
        if (done % 50 == 0) {
            std::cout << "  " << done << " / " << total << " done\n";
        }
    }

    std::string jsonPath = "results.json";
    {
        std::ofstream file(jsonPath);
        if (!file.is_open()) {
            std::cerr << "Cannot write results.json\n";
            return 1;
        }
        file << output.dump(2);
    }
    std::cout << "\nResults saved to " << jsonPath << "\n";

    std::cout << "Launching plot.py...\n";

    std::string cmd = "python plot.py " + jsonPath;
    int ret = system(cmd.c_str());
    if (ret != 0) {
        cmd = "python3 plot.py " + jsonPath;
        system(cmd.c_str());
    }

    return 0;
}