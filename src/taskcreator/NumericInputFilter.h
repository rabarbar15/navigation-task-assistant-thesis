#pragma once

class wxWindow;

namespace taskcreator {

/*
 * Rekurencyjnie odnajduje wszystkie kontrolki:
 *
 * - wxSpinCtrl,
 * - wxSpinCtrlDouble
 *
 * znajdujące się pod wskazanym oknem i blokuje
 * wpisywanie niedozwolonych znaków.
 */
void ApplyNumericInputFilters(
    wxWindow* root
);

} // namespace taskcreator
