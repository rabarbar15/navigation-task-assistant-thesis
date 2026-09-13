#include "task/JsonTaskLoader.h"
#include "task/JsonTaskSerializer.h"
#include "taskcreator/TaskCreatorController.h"
#include "taskcreator/TaskDraftSerializer.h"

#include <wx/filefn.h>
#include <wx/filename.h>
#include <wx/init.h>
#include <wx/string.h>

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

std::string ToUtf8(
    const wxString& value
)
{
    return std::string(
        value.utf8_str()
    );
}

void Require(
    bool condition,
    const std::string& message
)
{
    if (!condition) {
        throw std::runtime_error(
            message
        );
    }
}

void TestNewTask()
{
    taskcreator::TaskCreatorController
        controller;

    Require(
        !controller.GetDraft().IsDirty(),
        "New controller draft should be clean"
    );

    Require(
        !controller.GetDraft().HasSourceFile(),
        "New controller draft should have no source file"
    );

    Require(
        controller.NextPositionId() ==
            "pos-001",
        "Unexpected first position ID"
    );

    const auto validation =
        controller.Validate();

    Require(
        validation.HasErrors(),
        "Empty task should contain validation errors"
    );
}

void TestEditingMarksDraftDirty()
{
    taskcreator::TaskCreatorController
        controller;

    task::TaskDefinition& definition =
        controller.EditDefinition();

    definition.meta.title =
        "Edited task";

    Require(
        controller.GetDraft().IsDirty(),
        "Editing should mark draft as dirty"
    );

    Require(
        controller.GetDefinition()
            .meta
            .title ==
            "Edited task",
        "Edited title was not preserved"
    );
}

void TestInvalidTaskCannotBeExported()
{
    taskcreator::TaskCreatorController
        controller;

    const wxString temporaryPath =
        wxFileName::CreateTempFileName(
            "invalid_task_export_"
        );

    Require(
        !temporaryPath.IsEmpty(),
        "Could not create temporary path"
    );

    wxRemoveFile(
        temporaryPath
    );

    wxString errorMessage;

    const bool exported =
        controller.ExportTaskToFile(
            temporaryPath,
            &errorMessage
        );

    Require(
        !exported,
        "Invalid empty task should not be exported"
    );

    Require(
        !errorMessage.IsEmpty(),
        "Invalid export should return an error message"
    );

    Require(
        !wxFileExists(temporaryPath),
        "Invalid export unexpectedly created a file"
    );
}

void TestImportAndExport(
    const wxString& sourcePath
)
{
    taskcreator::TaskCreatorController
        controller;

    wxString errorMessage;

    Require(
        controller.ImportTaskFromFile(
            sourcePath,
            &errorMessage
        ),
        "Import failed: " +
            ToUtf8(errorMessage)
    );

    Require(
        !controller.GetDraft().IsDirty(),
        "Imported task should initially be clean"
    );

    Require(
        controller.GetDraft().HasSourceFile(),
        "Imported task should have a source path"
    );

    Require(
        !controller.GetDefinition()
             .solution
             .positions
             .empty(),
        "Imported task has no positions"
    );

    Require(
        !controller.GetDefinition()
             .steps
             .empty(),
        "Imported task has no steps"
    );

    const task::TaskTimezone& timezone =
        controller.GetDefinition()
            .navigation
            .timezone;

    std::cerr
        << "Imported timezone:"
        << " valid="
        << (timezone.isValid ? 1 : 0)
        << " name=["
        << ToUtf8(timezone.name)
        << "] offset=["
        << ToUtf8(timezone.offset)
        << "] length="
        << timezone.offset.length()
        << '\n';

    const auto validation =
        controller.Validate();

    if (validation.HasErrors()) {
        std::cerr
            << "Imported fixture validation issues:\n";

        for (const taskcreator::DraftIssue& issue :
            validation.issues) {

            std::cerr
                << "- severity="
                << static_cast<int>(
                    issue.severity
                )
                << " path="
                << ToUtf8(issue.path)
                << " message="
                << ToUtf8(issue.message)
                << '\n';
        }
    }

    Require(
        !validation.HasErrors(),
        "Imported fixture should pass draft validation"
    );

    const wxString exportedPath =
        wxFileName::CreateTempFileName(
            "task_creator_export_"
        );

    Require(
        !exportedPath.IsEmpty(),
        "Could not create export path"
    );

    wxRemoveFile(
        exportedPath
    );

    Require(
        controller.ExportTaskToFile(
            exportedPath,
            &errorMessage
        ),
        "Export failed: " +
            ToUtf8(errorMessage)
    );

    Require(
        wxFileExists(exportedPath),
        "Exported task file does not exist"
    );

    Require(
        !controller.GetDraft().IsDirty(),
        "Exported task should be clean"
    );

    task::TaskDefinition reloadedDefinition;

    Require(
        task::JsonTaskLoader::LoadFromFile(
            exportedPath,
            reloadedDefinition,
            &errorMessage
        ),
        "Reloading exported task failed: " +
            ToUtf8(errorMessage)
    );

    Require(
        reloadedDefinition.solution.positions.size() ==
            controller.GetDefinition()
                .solution
                .positions
                .size(),
        "Position count differs after export"
    );

    Require(
        reloadedDefinition.solution.legs.size() ==
            controller.GetDefinition()
                .solution
                .legs
                .size(),
        "Leg count differs after export"
    );

    Require(
        reloadedDefinition.steps.size() ==
            controller.GetDefinition()
                .steps
                .size(),
        "Step count differs after export"
    );

    wxRemoveFile(
        exportedPath
    );
}

void RequireJsonEqual(
    const nlohmann::json& expected,
    const nlohmann::json& actual,
    const std::string& message
)
{
    if (expected == actual) {
        return;
    }

    std::cerr
        << "\nExpected:\n"
        << expected.dump(2)
        << "\n\nActual:\n"
        << actual.dump(2)
        << "\n";

    throw std::runtime_error(message);
}

void RemoveTemporaryFile(
    const wxString& path
)
{
    if (wxFileExists(path)) {
        wxRemoveFile(path);
    }
}

void TestDraftAndRuntimeRoundTrip(
    const wxString& sourcePath
)
{
    wxString errorMessage;

    taskcreator::TaskCreatorController original;

    Require(
        original.ImportTaskFromFile(
            sourcePath,
            &errorMessage
        ),
        "Initial import failed: " +
            ToUtf8(errorMessage)
    );

    Require(
        !original.Validate().HasErrors(),
        "Initial task should pass validation"
    );

    const wxString draftPath =
        wxFileName::CreateTempFileName(
            "task_creator_round_trip_draft_"
        );

    const wxString runtimePath =
        wxFileName::CreateTempFileName(
            "task_creator_round_trip_runtime_"
        );

    Require(
        !draftPath.IsEmpty() &&
        !runtimePath.IsEmpty(),
        "Could not create temporary round-trip paths"
    );

    RemoveTemporaryFile(draftPath);
    RemoveTemporaryFile(runtimePath);

    Require(
        original.SaveDraftToFile(
            draftPath,
            &errorMessage
        ),
        "Saving draft failed: " +
            ToUtf8(errorMessage)
    );

    Require(
        wxFileExists(draftPath),
        "Draft file was not created"
    );

    Require(
        !original.GetDraft().IsDirty(),
        "Saved draft should be clean"
    );

    taskcreator::TaskCreatorController
        loadedDraft;

    Require(
        loadedDraft.ImportTaskFromFile(
            draftPath,
            &errorMessage
        ),
        "Reloading draft failed: " +
            ToUtf8(errorMessage)
    );

    RequireJsonEqual(
        taskcreator::TaskDraftSerializer::ToJson(
            original.GetDefinition()
        ),
        taskcreator::TaskDraftSerializer::ToJson(
            loadedDraft.GetDefinition()
        ),
        "Draft round-trip changed task data"
    );

    Require(
        !loadedDraft.GetDraft().IsDirty(),
        "Reloaded draft should initially be clean"
    );

    task::TaskDefinition& edited =
        loadedDraft.EditDefinition();

    edited.meta.title +=
        " - edited after reload";

    edited.meta.description =
        "Description edited after draft reload.";

    if (!edited.steps.empty()) {
        edited.steps.front().instruction +=
            " Edited instruction.";
    }

    if (!edited.pois.empty()) {
        edited.pois.front().description =
            "Edited POI description.";
    }

    Require(
        loadedDraft.GetDraft().IsDirty(),
        "Editing should mark reloaded draft as dirty"
    );

    Require(
        !loadedDraft.Validate().HasErrors(),
        "Edited task should remain valid"
    );

    const nlohmann::json expectedRuntimeJson =
        task::JsonTaskSerializer::ToJson(
            loadedDraft.GetDefinition()
        );

    Require(
        loadedDraft.ExportTaskToFile(
            runtimePath,
            &errorMessage
        ),
        "Runtime export failed: " +
            ToUtf8(errorMessage)
    );

    Require(
        wxFileExists(runtimePath),
        "Runtime JSON file was not created"
    );

    task::TaskDefinition runtimeDefinition;

    Require(
        task::JsonTaskLoader::LoadFromFile(
            runtimePath,
            runtimeDefinition,
            &errorMessage
        ),
        "Reloading runtime JSON failed: " +
            ToUtf8(errorMessage)
    );

    RequireJsonEqual(
        expectedRuntimeJson,
        task::JsonTaskSerializer::ToJson(
            runtimeDefinition
        ),
        "Runtime JSON round-trip changed task semantics"
    );

    taskcreator::TaskCreatorController
        importedRuntime;

    Require(
        importedRuntime.ImportTaskFromFile(
            runtimePath,
            &errorMessage
        ),
        "Importing runtime JSON into creator failed: " +
            ToUtf8(errorMessage)
    );

    Require(
        !importedRuntime.Validate().HasErrors(),
        "Runtime task imported into creator "
        "should remain valid"
    );

    RequireJsonEqual(
        expectedRuntimeJson,
        task::JsonTaskSerializer::ToJson(
            importedRuntime.GetDefinition()
        ),
        "Importing runtime JSON into Task Creator "
        "changed task semantics"
    );

    Require(
        importedRuntime.GetDefinition().meta.title.EndsWith(
            " - edited after reload"
        ),
        "Edited title was lost during round-trip"
    );

    Require(
        importedRuntime.GetDefinition().meta.description ==
            "Description edited after draft reload.",
        "Edited description was lost during round-trip"
    );

    if (!importedRuntime.GetDefinition().steps.empty()) {
        Require(
            importedRuntime
                .GetDefinition()
                .steps
                .front()
                .instruction
                .EndsWith(" Edited instruction."),
            "Edited step instruction was lost"
        );
    }

    if (!importedRuntime.GetDefinition().pois.empty()) {
        Require(
            importedRuntime
                .GetDefinition()
                .pois
                .front()
                .description ==
                "Edited POI description.",
            "Edited POI description was lost"
        );
    }

    RemoveTemporaryFile(draftPath);
    RemoveTemporaryFile(runtimePath);
}

}

int main(
    int argc,
    char** argv
)
{
    wxInitializer initializer;

    if (!initializer.IsOk()) {
        std::cerr
            << "Could not initialize wxWidgets.\n";

        return EXIT_FAILURE;
    }

    if (argc != 2) {
        std::cerr
            << "Usage: task_creator_controller_test "
            << "<valid-task.json>\n";

        return EXIT_FAILURE;
    }

    try {
        TestNewTask();
        TestEditingMarksDraftDirty();
        TestInvalidTaskCannotBeExported();

        TestImportAndExport(
            wxString::FromUTF8(
                argv[1]
            )
        );

        TestDraftAndRuntimeRoundTrip(
            wxString::FromUTF8(
                argv[1]
            )
        );

        std::cout
            << "TaskCreatorControllerTest: PASS\n";

        return EXIT_SUCCESS;
    } catch (const std::exception& exception) {
        std::cerr
            << "TaskCreatorControllerTest: FAIL\n"
            << exception.what()
            << '\n';

        return EXIT_FAILURE;
    }
}
