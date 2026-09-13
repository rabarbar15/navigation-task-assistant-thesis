#include "taskcreator/controls/CoordinateInput.h"

#include "navigation/CoordinateFormatter.h"

#include <wx/event.h>
#include <wx/string.h>

namespace taskcreator {

CoordinateInput::CoordinateInput(
    wxWindow* parent,
    task::CoordinateAxis axis
)
    : wxTextCtrl(
          parent,
          wxID_ANY
      ),
      m_axis(axis)
{
    SetMinSize(
        wxSize(180, -1)
    );

    if (m_axis ==
        task::CoordinateAxis::Latitude) {

        SetHint(
            wxString::FromUTF8(
                "55°40.100'N or 55.668333"
            )
        );

    } else {
        SetHint(
            wxString::FromUTF8(
                "010°06.400'E or 10.106667"
            )
        );
    }

    Bind(
        wxEVT_KILL_FOCUS,
        &CoordinateInput::OnKillFocus,
        this
    );
}

void CoordinateInput::SetCoordinate(
    double valueDeg
)
{
    ChangeValue(
        task::CoordinateFormatter::
            FormatDMM(
                valueDeg,
                m_axis ==
                    task::CoordinateAxis::
                        Latitude
            )
    );
}

void CoordinateInput::ClearCoordinate()
{
    ChangeValue(
        wxString()
    );
}

task::CoordinateParseResult
CoordinateInput::ParseValue() const
{
    return task::CoordinateParser::Parse(
        GetValue(),
        m_axis
    );
}

bool CoordinateInput::
IsCoordinateValid() const
{
    return ParseValue().isValid;
}

void CoordinateInput::Normalize()
{
    const task::CoordinateParseResult
        result =
            ParseValue();

    if (!result.isValid) {
        return;
    }

    SetCoordinate(
        result.valueDeg
    );
}

task::CoordinateAxis
CoordinateInput::GetAxis() const
{
    return m_axis;
}

void CoordinateInput::OnKillFocus(
    wxFocusEvent& event
)
{
    Normalize();

    event.Skip();
}

}
