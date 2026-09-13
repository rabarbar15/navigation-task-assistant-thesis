#include "taskcreator/TaskDraft.h"

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

void Require(
    bool condition,
    const std::string& message
)
{
    if (!condition) {
        throw std::runtime_error(message);
    }
}

void TestNewDraft()
{
    taskcreator::TaskDraft draft =
        taskcreator::TaskDraft::CreateNew();

    Require(
        !draft.IsDirty(),
        "New draft should not be dirty"
    );

    Require(
        !draft.HasSourceFile(),
        "New draft should not have a source file"
    );

    Require(
        draft.GetDefinition()
            .solution
            .positions
            .empty(),
        "New draft should have no positions"
    );

    Require(
        draft.GetDefinition()
            .steps
            .empty(),
        "New draft should have no steps"
    );
}

void TestDirtyState()
{
    taskcreator::TaskDraft draft =
        taskcreator::TaskDraft::CreateNew();

    draft.GetMutableDefinition()
        .meta
        .title = "Test task";

    draft.MarkDirty();

    Require(
        draft.IsDirty(),
        "Edited draft should be dirty"
    );

    Require(
        draft.GetDefinition()
            .meta
            .title == "Test task",
        "Draft title was not changed"
    );
}

void TestImportDefinition()
{
    task::TaskDefinition definition;

    definition.meta.title =
        "Imported task";

    definition.meta.author =
        "UJ 2026";

    taskcreator::TaskDraft draft =
        taskcreator::TaskDraft::FromDefinition(
            definition,
            "/tmp/imported-task.json"
        );

    Require(
        !draft.IsDirty(),
        "Imported draft should initially be clean"
    );

    Require(
        draft.HasSourceFile(),
        "Imported draft should have a source file"
    );

    Require(
        draft.GetSourceFilePath() ==
            "/tmp/imported-task.json",
        "Imported source path differs"
    );

    Require(
        draft.GetDefinition().meta.title ==
            "Imported task",
        "Imported title differs"
    );

    Require(
        draft.GetDefinition().meta.author ==
            "UJ 2026",
        "Imported author differs"
    );
}

void TestMarkSaved()
{
    taskcreator::TaskDraft draft =
        taskcreator::TaskDraft::CreateNew();

    draft.GetMutableDefinition()
        .meta
        .title = "Saved task";

    draft.MarkDirty();

    draft.MarkSaved(
        "/tmp/saved-task.json"
    );

    Require(
        !draft.IsDirty(),
        "Saved draft should not be dirty"
    );

    Require(
        draft.GetSourceFilePath() ==
            "/tmp/saved-task.json",
        "Saved source path differs"
    );
}

void TestReset()
{
    taskcreator::TaskDraft draft =
        taskcreator::TaskDraft::CreateNew();

    draft.GetMutableDefinition()
        .meta
        .title = "Temporary task";

    draft.MarkDirty();

    draft.MarkSaved(
        "/tmp/temporary-task.json"
    );

    draft.Reset();

    Require(
        !draft.IsDirty(),
        "Reset draft should not be dirty"
    );

    Require(
        !draft.HasSourceFile(),
        "Reset draft should not have a source file"
    );

    Require(
        draft.GetDefinition()
            .meta
            .title
            .IsEmpty(),
        "Reset draft should have an empty title"
    );
}

}

int main()
{
    try {
        TestNewDraft();
        TestDirtyState();
        TestImportDefinition();
        TestMarkSaved();
        TestReset();

        std::cout
            << "TaskDraftTest: PASS\n";

        return EXIT_SUCCESS;
    } catch (const std::exception& exception) {
        std::cerr
            << "TaskDraftTest: FAIL\n"
            << exception.what()
            << '\n';

        return EXIT_FAILURE;
    }
}
