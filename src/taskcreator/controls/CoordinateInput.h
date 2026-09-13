#pragma once

#include "navigation/CoordinateParser.h"

#include <wx/textctrl.h>

namespace taskcreator {

class CoordinateInput final
    : public wxTextCtrl {
public:
    CoordinateInput(
        wxWindow* parent,
        task::CoordinateAxis axis
    );

    void SetCoordinate(
        double valueDeg
    );

    void ClearCoordinate();

    task::CoordinateParseResult
    ParseValue() const;

    bool IsCoordinateValid() const;

    void Normalize();

    task::CoordinateAxis
    GetAxis() const;

private:
    void OnKillFocus(
        wxFocusEvent& event
    );

    task::CoordinateAxis m_axis;
};

} // namespace taskcreator
