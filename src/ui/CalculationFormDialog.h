#pragma once

#include "task/TaskStep.h"
#include "task/UserSolution.h"

#include <string>
#include <vector>
#include <wx/dialog.h>

class wxTextCtrl;
class wxStaticText;

namespace task {

class CalculationFormDialog : public wxDialog {
public:
    CalculationFormDialog(
        wxWindow* parent,
        const TaskStep& step
    );
    void SetErrorMessage(const wxString& message);

    void SetAnswers(
        const std::vector<CalculationAnswer>& answers
    );

    std::vector<CalculationAnswer> GetAnswers() const;

private:
    struct FieldControl {
        std::string id;
        wxString label;
        wxString unit;
        wxTextCtrl* textCtrl = nullptr;
    };

private:
    std::vector<FieldControl> m_fields;
    wxStaticText* m_errorText = nullptr;
};

}