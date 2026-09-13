#ifndef _OBSERVED_POSITION_TOOL_H_
#define _OBSERVED_POSITION_TOOL_H_

#include "Tool.h"
#include "ocpn_plugin.h"
#include "navigation/NavigationTypes.h"

#include <wx/datetime.h>
#include <wx/colour.h>
#include <wx/string.h>
#include <wx/gdicmn.h>

#include <vector>

namespace task {

class ObservedPositionTool : public Tool {
public:
    ObservedPositionTool();
    ~ObservedPositionTool() override;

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

    bool HasMarkers() const { return !m_observations.empty(); }
    size_t GetMarkerCount() const { return m_observations.size(); }

    bool HasObservation() const;
    double GetObservedLat() const;
    double GetObservedLon() const;
    bool HasPosition() const;
    Position GetPosition() const;
    wxString GetObservedPositionText() const;

    void ClearMarkers();

private:
    struct Observation {
        double lat = 0.0;
        double lon = 0.0;
        wxPoint pixel;
        wxDateTime time;
        wxString label;
        bool isValid = false;
    };

    void DrawObservedMarkerGL(const wxPoint& p, double scale) const;

private:
    std::vector<Observation> m_observations;

    bool m_hasMarkedPosition = false;

    wxString FormatObservationLabel(const Observation& observation) const;

    void DrawObservationLabelGL(const wxPoint& p,
                                const Observation& observation,
                                double scale) const;
    // wxString FormatCoordDMM(double value, bool isLatitude) const;
    Position m_position;

    };
} // namespace task

#endif