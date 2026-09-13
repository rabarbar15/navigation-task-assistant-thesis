#pragma once

#include "tool/Tool.h"
// #include "task/UserSolution.h"
#include "navigation/GeoPoint.h"
#include "ocpn_plugin.h"

namespace task {

enum class BearingLinePhase {
    Inactive,
    SelectingOrigin,
    SelectingDirection,
    Finished
};

enum class BearingDirection {
    ToObject,
    FromObject
};

struct BearingLineResult {
    GeoPoint origin;

    // Namiar ze statku na obiekt.
    double observedBearingDeg = 0.0;

    // Kierunek linii rysowanej od obiektu.
    double lineCourseDeg = 0.0;

    BearingDirection direction =
        BearingDirection::ToObject;

    bool isValid = false;
};

class BearingLineTool : public Tool {
public:
    BearingLineTool() = default;
    ~BearingLineTool() override = default;

    void Activate() override;
    void Deactivate() override;
    void Reset() override;

    bool OnMouseClick(
        const wxPoint& pixel,
        double lat,
        double lon
    ) override;

    bool OnMouseMove(
        const wxPoint& pixel,
        double lat,
        double lon
    ) override;

    bool OnMouseDrag(
        const wxPoint& pixel,
        double lat,
        double lon
    ) override;

    bool OnKeyPress(int keyCode) override;

    void Render(
        wxDC& dc,
        const PlugIn_ViewPort& vp
    ) override;

    void RenderGL(
        const PlugIn_ViewPort& vp
    ) override;

    void RenderGL(
        const PlugIn_ViewPort& vp,
        double scale
    );

    wxString GetName() const override;
    wxString GetHelpText() const override;
    wxString GetStatusText() const override;
    wxString GetShortDescription() const override;

    bool StartInteractivePlotting();
    bool IsInteractivePlotting() const;

    void SetLockedOrigin(
        const GeoPoint& origin,
        const wxString& label
    );

    void ClearLockedOrigin();
    bool HasLockedOrigin() const;

    void SetBearingDirection(
        BearingDirection direction
    );

    void SetShowExactBearing(bool visible);

    bool HasLine() const;
    bool HasResult() const;

    BearingLineResult GetResult() const;

    void ClearLine();

private:
    bool UpdateDirectionPreview(
        const GeoPoint& pointerPosition
    );

    bool FinalizeLine();

    static double NormalizeAngleDeg(
        double angleDeg
    );

    static double CalculateRhumbBearingDeg(
        const GeoPoint& from,
        const GeoPoint& to
    );

    void DrawBearingLabelGL(
        const wxPoint& anchor,
        double observedBearingDeg,
        double lineCourseDeg,
        double scale
    ) const;

private:
    BearingLinePhase m_phase =
        BearingLinePhase::Inactive;

    BearingDirection m_direction =
        BearingDirection::ToObject;

    GeoPoint m_lockedOrigin;
    wxString m_lockedOriginLabel;
    bool m_hasLockedOrigin = false;

    GeoPoint m_origin;
    wxString m_originLabel;
    bool m_hasOrigin = false;

    GeoPoint m_previewEnd;
    bool m_hasPreviewEnd = false;

    GeoPoint m_finalEnd;

    double m_previewLineCourseDeg = 0.0;
    double m_previewObservedBearingDeg = 0.0;

    // Długość wizualna linii.
    double m_displayLengthNm = 60.0;

    BearingLineResult m_result;
    bool m_hasLine = false;

    bool m_showExactBearing = false;
};

} // namespace task