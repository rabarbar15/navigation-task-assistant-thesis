#include "taskcreator/TaskDraft.h"

namespace taskcreator {

namespace {

task::TaskDefinition CreateDefaultTaskDefinition()
{
    task::TaskDefinition definition;

    static constexpr double deviations[] = {
         8.0,
         8.0,
         7.0,
         6.0,
         6.0,
         4.0,
         2.0,
         0.0,
        -2.0,
        -3.0,
        -4.0,
        -5.0,
        -5.0,
        -6.0,
        -6.0,
        -7.0,
        -6.0,
        -4.0,
        -2.0,
        -1.0,
        -1.0,
         0.0,
         1.0,
         3.0,
         3.0,
         4.0,
         5.0,
         6.0,
         7.0,
         9.0,
         9.0,
        10.0,
         9.0,
         9.0,
         8.0,
         8.0
    };

    auto& table =
        definition.navigation
            .compassDeviationTable;

    table.reserve(
        sizeof(deviations) /
        sizeof(deviations[0])
    );

    for (std::size_t index = 0;
         index <
             sizeof(deviations) /
             sizeof(deviations[0]);
         ++index) {

        task::CompassDeviationEntry entry;

        entry.headingDeg =
            static_cast<double>(
                index * 10
            );

        entry.deviationDeg =
            deviations[index];

        table.push_back(
            entry
        );
    }

    return definition;
}

}

TaskDraft TaskDraft::CreateNew()
{
    TaskDraft draft;

    draft.m_definition =
        CreateDefaultTaskDefinition();

    draft.m_sourceFilePath.clear();
    draft.m_isDirty = false;

    return draft;
}

TaskDraft TaskDraft::FromDefinition(
    const task::TaskDefinition& definition,
    const wxString& sourceFilePath
)
{
    TaskDraft draft;

    draft.m_definition = definition;
    draft.m_sourceFilePath = sourceFilePath;
    draft.m_isDirty = false;

    return draft;
}

const task::TaskDefinition&
TaskDraft::GetDefinition() const
{
    return m_definition;
}

task::TaskDefinition&
TaskDraft::GetMutableDefinition()
{
    return m_definition;
}

const wxString&
TaskDraft::GetSourceFilePath() const
{
    return m_sourceFilePath;
}

bool TaskDraft::HasSourceFile() const
{
    return !m_sourceFilePath.IsEmpty();
}

bool TaskDraft::IsDirty() const
{
    return m_isDirty;
}

void TaskDraft::MarkDirty()
{
    m_isDirty = true;
}

void TaskDraft::MarkSaved(
    const wxString& sourceFilePath
)
{
    m_sourceFilePath = sourceFilePath;
    m_isDirty = false;
}

void TaskDraft::ReplaceDefinition(
    const task::TaskDefinition& definition,
    const wxString& sourceFilePath
)
{
    m_definition = definition;
    m_sourceFilePath = sourceFilePath;
    m_isDirty = false;
}

void TaskDraft::Reset()
{
    m_definition =
        CreateDefaultTaskDefinition();

    m_sourceFilePath.clear();
    m_isDirty = false;
}

}
