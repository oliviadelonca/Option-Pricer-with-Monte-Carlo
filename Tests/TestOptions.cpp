#include <iostream>
#include <cmath>
#include <random>
#include "Options/EuropeanOption.h"
#include "Options/AmericanOption.h"
#include "BlackScholes/BlackScholes.h"
#include "MonteCarlo/MonteCarlo.h"
#include "Strategy/StrategyReplication.h"

// Function to compare two values with a given tolerance
bool approxEqual(double a, double b, double tol = 1e-4) {
    return std::fabs(a - b) < tol;
}

int main() {
    // Test parameters
    double S = 100.0;
    double K = 100.0;
    double T = 1.0;
    double r = 0.05;
    double sigma = 0.2;
    int nSimulations = 100000;

    // Black-Scholes reference values for comparison
    double refCallPrice = 10.4506;
    double refCallDelta = 0.6368;
    double refPutPrice  = 5.5735;
    double refPutDelta  = -0.3632;

    // Creating the options
    EuropeanOption callOption(S, K, T, r, sigma, true);
    EuropeanOption putOption(S, K, T, r, sigma, false);
    AmericanOption callAm(S, K, T, r, sigma, true);
    AmericanOption putAm(S, K, T, r, sigma, false);

    // Pricers
    BlackScholes bs;
    MonteCarlo mc;

    // 1. European options: Black-Scholes
    std::cout << "Tests European options (Black-Scholes)" << std::endl;

    double callPriceBS = bs.prix(callOption);
    double callDeltaBS = bs.delta(callOption);
    double putPriceBS  = bs.prix(putOption);
    double putDeltaBS  = bs.delta(putOption);

    std::cout << "Call Price: " << (approxEqual(callPriceBS, refCallPrice) ? "OK" : "FAIL")
              << " (" << callPriceBS << ")" << std::endl;
    std::cout << "Call Delta: " << (approxEqual(callDeltaBS, refCallDelta) ? "OK" : "FAIL")
              << " (" << callDeltaBS << ")" << std::endl;
    std::cout << "Put Price:  " << (approxEqual(putPriceBS, refPutPrice) ? "OK" : "FAIL")
              << " (" << putPriceBS << ")" << std::endl;
    std::cout << "Put Delta:  " << (approxEqual(putDeltaBS, refPutDelta) ? "OK" : "FAIL")
              << " (" << putDeltaBS << ")" << std::endl;

    // 2. American options: Monte Carlo (Longstaff-Schwartz)

    std::cout << "\nTests American options (Monte Carlo)" << std::endl;

    double callAmPriceMC = mc.prix(callAm, nSimulations);
    double putAmPriceMC  = mc.prix(putAm, nSimulations);

    // No dividends: early exercise is never optimal for a call, so it must match the European call
    std::cout << "American Call: " << (approxEqual(callAmPriceMC, callPriceBS, 0.15) ? "OK" : "FAIL")
              << " (MC=" << callAmPriceMC << ", European call=" << callPriceBS << ")" << std::endl;

    // The early-exercise premium makes the American put worth more than the European put
    std::cout << "American Put:  " << (putAmPriceMC > putPriceBS ? "OK" : "FAIL")
              << " (MC=" << putAmPriceMC << ", European put=" << putPriceBS << ")" << std::endl;

    // 3. Replication (delta hedging)
    std::cout << "\nTests Replication" << std::endl;
    std::mt19937 gen(42);
    int nPaths = 5000;

    for (int nReb : {10, 50, 250}) {
        double sum = 0.0, sumSq = 0.0;
        for (int p = 0; p < nPaths; ++p) {
            double e = StrategyReplication::hedgingError(callOption, nReb, gen);
            sum += e;
            sumSq += e * e;
        }
        double mean = sum / nPaths;
        double stdDev = std::sqrt(sumSq / nPaths - mean * mean);
        std::cout << "Rebalancements=" << nReb << "  mean error=" << mean << "  std=" << stdDev << std::endl;
    }

    return 0;
}
