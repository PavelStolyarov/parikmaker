#pragma once
#include <vector>
#include <queue>
#include <random>


struct SimParams {
    int    K;       // количество мастеров
    int    N;       // максимальный размер очереди ожидания
    double P;       // вероятность прихода клиента за минуту
    int    t = 15;  // время обслуживания одного клиента (минут)
    int    T = 480; // время работы парикмахерской (минут)
};


struct SimResult {
    double Q;      // обслужено клиентов
    double Qloss;  // потеряно клиентов
    double rho;    // средняя загрузка мастеров (0.0 - 1.0)
    double L;      // средняя длина очереди
};


inline SimResult runSimulation(const SimParams& p, unsigned int seed) {

    std::mt19937 rng(seed);

    std::bernoulli_distribution clientArrives(p.P); // p - true, (1 - P) - false


    std::vector<int> masters(p.K, 0); // 0 - free, >0 - minutes left

    int queueSize = 0;

    std::queue<int> waitingQueue;

    int totalServed    = 0; // обслужено
    int totalLost      = 0; // потеряно
    long long busySum  = 0; // сумма занятых мастеров по минутам (для средней загрузки мастеров)
    long long queueSum = 0; // сумма длины очереди по минутам (для L)

    for (int minute = 0; minute < p.T; ++minute) {

        for (int i = 0; i < p.K; ++i) {
            if (masters[i] > 0) {
                masters[i]--; // прошла одна минута

                if (masters[i] == 0) {
                    if (!waitingQueue.empty()) {
                        waitingQueue.pop();    // убираем из очереди
                        masters[i] = p.t;      // мастер занят на t минут
                        totalServed++;         // клиент обслужен
                    }
                }
            }
        }

        if (clientArrives(rng)) {

            bool foundMaster = false;
            for (int i = 0; i < p.K; ++i) {
                if (masters[i] == 0) {
                    masters[i] = p.t;
                    totalServed++;
                    foundMaster = true;
                    break; 
                }
            }

            if (!foundMaster) {
                if ((int)waitingQueue.size() < p.N) {
                    waitingQueue.push(1); // добавляем клиента в очередь
                }
                else {
                    totalLost++;
                }
            }
        }

        int busyNow = 0;
        for (int i = 0; i < p.K; ++i) {
            if (masters[i] > 0) busyNow++;
        }
        busySum += busyNow;
        queueSum += (int)waitingQueue.size();
    }


    double rho = (double)busySum / (double)(p.T * p.K);

    double L = (double)queueSum / (double)p.T; //  average queue length over time

    return SimResult{
        (double)totalServed,
        (double)totalLost,
        rho,
        L
    };
}


inline SimResult averageResults(const std::vector<SimResult>& results) {
    SimResult avg{ 0, 0, 0, 0 };
    for (const auto& r : results) {
        avg.Q     += r.Q;
        avg.Qloss += r.Qloss;
        avg.rho   += r.rho;
        avg.L     += r.L;
    }
    double n = (double)results.size();
    avg.Q     /= n;
    avg.Qloss /= n;
    avg.rho   /= n;
    avg.L     /= n;
    return avg;
}