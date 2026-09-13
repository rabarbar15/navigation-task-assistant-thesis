#pragma once

#include "navigation/NavigationTypes.h"
#include "task/BearingObservation.h"

#include <string>
#include <vector>
#include <wx/string.h>

namespace task {

struct CalculationAnswer {
    std::string id;
    wxString label;
    wxString unit;

    double value = 0.0;
    bool isValid = false;
};

struct UserSolution {
    bool hasObservedPosition = false;
    Position observedPosition;

    std::vector<Leg> legs;

    std::vector<CalculationAnswer> calculationAnswers;
    bool hasCalculationAnswers = false;

    void ClearObservedPosition()
    {
        hasObservedPosition = false;
        observedPosition = Position{};
    }

    void SetObservedPosition(const Position& position)
    {
        observedPosition = position;
        hasObservedPosition = position.isValid;
    }

    void AddOrReplaceLastLeg(const Leg& leg)
    {
        if (!leg.isValid) {
            return;
        }

        if (legs.empty()) {
            legs.push_back(leg);
        } else {
            legs.back() = leg;
        }
    }

    void ClearLegs()
    {
        legs.clear();
    }

    bool HasCourseLineResult() const
    {
        return !legs.empty() && legs.back().isValid;
    }

    const Leg* GetLastLeg() const
    {
        if (!HasCourseLineResult()) {
            return nullptr;
        }

        return &legs.back();
    }

    void SetCalculationAnswers(const std::vector<CalculationAnswer>& answers)
    {
        calculationAnswers = answers;
        hasCalculationAnswers = !answers.empty();
    }

    void ClearCalculationAnswers()
    {
        calculationAnswers.clear();
        hasCalculationAnswers = false;
    }

    void ClearAll()
    {
        ClearObservedPosition();
        ClearLegs();
        ClearCalculationAnswers();
        ClearBearingObservation();
    }

    void SetBearingObservation(
        const BearingObservation& observation
    )
    {
        bearingObservation = observation;
        hasBearingObservation =
            observation.isValid;
    }

    void ClearBearingObservation()
    {
        bearingObservation =
            BearingObservation{};

        hasBearingObservation = false;
    }

    BearingObservation bearingObservation;
    bool hasBearingObservation = false;
};

} // namespace task