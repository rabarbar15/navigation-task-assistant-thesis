#include "taskcreator/NumericInputFilter.h"

#include <wx/spinctrl.h>
#include <wx/string.h>
#include <wx/window.h>

#include <memory>

namespace taskcreator {

namespace {

struct NumericFilterState {
    bool updating = false;
    wxString lastValidText;
};

bool IsAsciiDigit(
    wxUniChar character
)
{
    return character >= '0' &&
           character <= '9';
}

bool ContainsDigit(
    const wxString& text
)
{
    for (const wxUniChar character : text) {
        if (IsAsciiDigit(character)) {
            return true;
        }
    }

    return false;
}

bool IsValidPartialNumericText(
    const wxString& text,
    bool allowDecimal,
    bool allowNegative
)
{

    if (text.IsEmpty()) {
        return true;
    }

    bool decimalSeparatorSeen = false;

    for (std::size_t index = 0;
         index < text.length();
         ++index) {

        const wxUniChar character =
            text[index];

        if (IsAsciiDigit(character)) {
            continue;
        }

        if (allowDecimal &&
            (character == '.' ||
             character == ',')) {

            if (decimalSeparatorSeen) {
                return false;
            }

            decimalSeparatorSeen = true;
            continue;
        }

        if (allowNegative &&
            character == '-' &&
            index == 0) {

            continue;
        }

        return false;
    }

    return true;
}

void BindDoubleFilter(
    wxSpinCtrlDouble* control
)
{
    if (!control) {
        return;
    }

    const bool allowNegative =
        control->GetMin() < 0.0;

    auto state =
        std::make_shared<
            NumericFilterState
        >();

    state->lastValidText =
        wxString::Format(
            "%.*f",
            static_cast<int>(
                control->GetDigits()
            ),
            control->GetValue()
        );

    control->Bind(
        wxEVT_TEXT,
        [
            control,
            state,
            allowNegative
        ](
            wxCommandEvent& event
        ) {
            if (state->updating) {
                event.Skip();
                return;
            }

            const wxString text =
                event.GetString();

            if (IsValidPartialNumericText(
                    text,
                    true,
                    allowNegative
                )) {

                if (ContainsDigit(text)) {
                    state->lastValidText =
                        text;
                }

                event.Skip();
                return;
            }

            state->updating = true;

            control->SetValue(
                state->lastValidText
            );

            state->updating = false;
        }
    );
}

void BindIntegerFilter(
    wxSpinCtrl* control
)
{
    if (!control) {
        return;
    }

    const bool allowNegative =
        control->GetMin() < 0;

    auto state =
        std::make_shared<
            NumericFilterState
        >();

    state->lastValidText =
        wxString::Format(
            "%d",
            control->GetValue()
        );

    control->Bind(
        wxEVT_TEXT,
        [
            control,
            state,
            allowNegative
        ](
            wxCommandEvent& event
        ) {
            if (state->updating) {
                event.Skip();
                return;
            }

            const wxString text =
                event.GetString();

            if (IsValidPartialNumericText(
                    text,
                    false,
                    allowNegative
                )) {

                if (ContainsDigit(text)) {
                    state->lastValidText =
                        text;
                }

                event.Skip();
                return;
            }

            state->updating = true;

            control->SetValue(
                state->lastValidText
            );

            state->updating = false;
        }
    );
}

void ApplyToWindowTree(
    wxWindow* window
)
{
    if (!window) {
        return;
    }

    if (auto* doubleControl =
            wxDynamicCast(
                window,
                wxSpinCtrlDouble
            )) {

        BindDoubleFilter(
            doubleControl
        );
    } else if (auto* integerControl =
                   wxDynamicCast(
                       window,
                       wxSpinCtrl
                   )) {

        BindIntegerFilter(
            integerControl
        );
    }

    const wxWindowList& children =
        window->GetChildren();

    for (wxWindowList::
             compatibility_iterator node =
             children.GetFirst();
         node;
         node = node->GetNext()) {

        ApplyToWindowTree(
            node->GetData()
        );
    }
}

}

void ApplyNumericInputFilters(
    wxWindow* root
)
{
    ApplyToWindowTree(
        root
    );
}

}
