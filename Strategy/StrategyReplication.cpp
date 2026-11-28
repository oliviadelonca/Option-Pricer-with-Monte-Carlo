#include <random> 
#include <cmath>
#include <algorithm> 
#include "Strategy/StrategyReplication.h"
#include "Options/EuropeanOption.h"

double StrategyReplication::delta(const Option& option) {
    return BlackScholes::delta(option);
}

double StrategyReplication::cash(const Option& option, double S_current) {
    double deltaOpt = delta(option);
    double C0 = BlackScholes::prix(option);
    return C0 - deltaOpt * S_current;
}

double StrategyReplication::PortfolioValue(const Option& option, double S_current) {
    double deltaOpt = delta(option);
    double B = cash(option, S_current);
    return deltaOpt * S_current + B;
}

double StrategyReplication::hedgingError(const Option& option, int nRebalancements, std::mt19937& gen) {
    double S0 = option.getS();
    double K = option.getK();
    double T = option.getT();
    double r = option.getR();
    double sigma = option.getSigma();
    bool call = option.getIsCall();

    double dt = T / nRebalancements;
    std::normal_distribution<> N(0.0, 1.0);

    // Initial hedge: delta shares of the underlying, the rest in cash
    double S = S0;
    double deltaPos = delta(option);
    double B = cash(option, S0);

    for (int i = 1; i <= nRebalancements; ++i) {
        // The underlying moves (geometric Brownian motion), the cash account earns the risk-free rate
        S *= std::exp((r - 0.5 * sigma * sigma) * dt + sigma * std::sqrt(dt) * N(gen));
        B *= std::exp(r * dt);

        // Rebalance at every date except maturity, using the Black-Scholes delta of the option with the remaining maturity
        if (i < nRebalancements) {
            EuropeanOption remaining(S, K, T - i * dt, r, sigma, call);
            double newDelta = delta(remaining);
            B -= (newDelta - deltaPos) * S;   // self-financing: the trade is paid from the cash account
            deltaPos = newDelta;
        }
    }

    double portfolioT = deltaPos * S + B;
    double payoff = call ? std::max(S - K, 0.0) : std::max(K - S, 0.0);
    return portfolioT - payoff;
}
