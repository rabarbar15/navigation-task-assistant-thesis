#pragma once

#include "Tool.h"
#include "ocpn_plugin.h"
#include "navigation/GeoPoint.h"
#include "navigation/NavigationTypes.h"

#include <wx/wx.h>

namespace task {

enum class CourseLinePhase {
    Inactive,
    SelectingDirection,
    SelectingDistance,
    Finished
};

class CourseLineTool : public Tool {
public:
    CourseLineTool();
    ~CourseLineTool() override;

    void Activate() override;
    void Deactivate() override;
    void Reset() override;

    bool OnMouseClick(const wxPoint& pixel, double lat, double lon) override;
    bool OnMouseMove(const wxPoint& pixel, double lat, double lon) override;
    bool OnMouseDrag(const wxPoint& pixel, double lat, double lon) override;
    bool OnKeyPress(int keyCode) override;

    void Render(wxDC& dc, const PlugIn_ViewPort& vp) override;
    void RenderGL(const PlugIn_ViewPort& vp) override;
    void RenderGL(const PlugIn_ViewPort& vp, double scale);

    wxString GetName() const override;
    wxString GetHelpText() const override;
    wxString GetStatusText() const override;
    wxString GetShortDescription() const override;

    bool HasLine() const;
    void ClearLine();

    bool HasResult() const;

    GeoPoint GetStartPoint() const;
    GeoPoint GetEndPoint() const;

    double GetCourseDeg() const;
    double GetDistanceNm() const;

    wxString GetEndPositionText() const;

    bool HasLeg() const;
    Leg GetLeg() const;
    Position GetEndPosition() const;
    void SetLockedStartPosition(const GeoPoint& point, const wxString& label);
    void ClearLockedStartPosition();
    bool HasLockedStartPosition() const;

    // bool BeginFromLockedStart();

    bool StartInteractivePlotting();

    bool UpdatePointerPosition(const GeoPoint& pointerPosition);

    bool ConfirmCurrentPhase();

    bool GoBackOnePhase();

    CourseLinePhase GetPhase() const;

    bool IsInteractivePlotting() const;

    bool HasPreviewEnd() const;

    const GeoPoint& GetPreviewEnd() const;

    double GetPreviewCourseDeg() const;

    double GetPreviewDistanceNm() const;

    void SetMeasurementLabelsVisible(bool visible);
    bool AreMeasurementLabelsVisible() const;

private:
    // bool PromptCourseInput(double& courseDeg, double& distanceNm) const;

    // wxString FormatCoordDMM(double value, bool isLatitude) const;
    wxString FormatEndLabel(bool detailed) const;

    void DrawCourseLineGL(const wxPoint& start,
                          const wxPoint& end,
                          double scale) const;

    void DrawEndMarkerGL(const wxPoint& p,
                         double scale) const;

    void DrawEndLabelGL(const wxPoint& p,
                        double scale) const;

    void DrawInteractiveLabelGL(
        const wxPoint& anchor,
        double scale
    ) const;

    void DrawInteractiveEndHandleGL(
        const wxPoint& point,
        double scale
    ) const;

    // bool BuildLineFromStart(const GeoPoint& start);
    // bool ShowCourseLineDialog();

    void ResetInteractiveState();
    bool FinalizeInteractiveLeg();

    bool UpdateDirectionPreview(
        const GeoPoint& pointerPosition
    );

    bool UpdateDistancePreview(
        const GeoPoint& pointerPosition
    );

private:
    GeoPoint m_start;
    GeoPoint m_end;

    double m_courseDeg = 0.0;
    double m_distanceNm = 0.0;

    bool m_hasLine = false;
    Leg m_leg;
    bool m_hasLockedStart = false;
    GeoPoint m_lockedStart;
    wxString m_lockedStartLabel;

    CourseLinePhase m_phase =
    CourseLinePhase::Inactive;

    double m_previewCourseDeg = 0.0;
    double m_previewDistanceNm = 0.0;

    GeoPoint m_pointerPosition;
    bool m_hasPointerPosition = false;

    GeoPoint m_previewEnd;
    bool m_hasPreviewEnd = false;
    bool m_showMeasurementLabels = false;
};

} // namespace task