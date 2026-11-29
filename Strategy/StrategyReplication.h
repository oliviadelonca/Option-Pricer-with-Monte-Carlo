#pragma once
#include <random> 
#include "Options/Option.h"
#include "BlackScholes/BlackScholes.h"

class StrategyReplication {
public:
    static double delta(const Option& option);
    static double cash(const Option& option, double S_current);
    static double PortfolioValue(const Option& option, double S_current);
    static double hedgingError(const Option& option, int nRebalancements, std::mt19937& gen);
};
