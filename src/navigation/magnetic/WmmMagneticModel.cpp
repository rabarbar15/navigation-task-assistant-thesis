#include "navigation/magnetic/WmmMagneticModel.h"

#include "navigation/magnetic/Wmm2025Coefficients.h"

extern "C" {
#include "GeomagnetismHeader.h"
}

#include <algorithm>
#include <cmath>
#include <cstring>
#include <memory>

namespace task {
namespace magnetic {

namespace {

struct ModelDeleter {
    void operator()(
        MAGtype_MagneticModel* model
    ) const
    {
        if (model) {
            MAG_FreeMagneticModelMemory(
                model
            );
        }
    }
};

using ModelPtr =
    std::unique_ptr<
        MAGtype_MagneticModel,
        ModelDeleter
    >;

double NormalizeLongitude(
    double longitudeDeg
)
{
    double value =
        std::fmod(
            longitudeDeg,
            360.0
        );

    if (value > 180.0) {
        value -= 360.0;
    }

    if (value < -180.0) {
        value += 360.0;
    }

    return value;
}

int CoefficientIndex(
    int n,
    int m
)
{
    return
        n * (n + 1) / 2 +
        m;
}

ModelPtr CreateBaseModel()
{
    const int maxDegree =
        detail::kWmm2025MaxDegree;

    const int numberOfTerms =
        (maxDegree + 1) *
        (maxDegree + 2) /
        2;

    ModelPtr model(
        MAG_AllocateModelMemory(
            numberOfTerms
        )
    );

    if (!model) {
        return nullptr;
    }

    model->epoch =
        detail::kWmm2025Epoch;

    model->min_year =
        detail::kWmm2025Epoch;

    model->CoefficientFileEndDate =
        detail::kWmm2025EndYear;

    model->nMax =
        maxDegree;

    model->nMaxSecVar =
        maxDegree;

    model->SecularVariationUsed =
        1;

    std::strncpy(
        model->ModelName,
        detail::kWmm2025ModelName,
        sizeof(model->ModelName) - 1
    );

    model->ModelName[
        sizeof(model->ModelName) - 1
    ] = '\0';

    std::fill_n(
        model->Main_Field_Coeff_G,
        numberOfTerms,
        0.0
    );

    std::fill_n(
        model->Main_Field_Coeff_H,
        numberOfTerms,
        0.0
    );

    std::fill_n(
        model->Secular_Var_Coeff_G,
        numberOfTerms,
        0.0
    );

    std::fill_n(
        model->Secular_Var_Coeff_H,
        numberOfTerms,
        0.0
    );

    for (const auto& coefficient :
         detail::kWmm2025Coefficients) {

        const int index =
            CoefficientIndex(
                coefficient.n,
                coefficient.m
            );

        if (index < 0 ||
            index >= numberOfTerms) {

            return nullptr;
        }

        model->Main_Field_Coeff_G[index] =
            coefficient.g;

        model->Main_Field_Coeff_H[index] =
            coefficient.h;

        model->Secular_Var_Coeff_G[index] =
            coefficient.dg;

        model->Secular_Var_Coeff_H[index] =
            coefficient.dh;
    }

    return model;
}

ModelPtr CreateTimedModel()
{
    const int maxDegree =
        detail::kWmm2025MaxDegree;

    const int numberOfTerms =
        (maxDegree + 1) *
        (maxDegree + 2) /
        2;

    return ModelPtr(
        MAG_AllocateModelMemory(
            numberOfTerms
        )
    );
}

bool IsInputValid(
    double latitudeDeg,
    double longitudeDeg,
    double decimalYear
)
{
    if (!std::isfinite(latitudeDeg) ||
        !std::isfinite(longitudeDeg) ||
        !std::isfinite(decimalYear)) {

        return false;
    }

    if (latitudeDeg < -90.0 ||
        latitudeDeg > 90.0) {

        return false;
    }

    if (decimalYear <
            detail::kWmm2025Epoch ||
        decimalYear >
            detail::kWmm2025EndYear) {

        return false;
    }

    return true;
}

}

WmmMagneticModelResult
WmmMagneticModel::Calculate(
    double latitudeDeg,
    double longitudeDeg,
    double decimalYear
)
{
    WmmMagneticModelResult result;

    if (!IsInputValid(
            latitudeDeg,
            longitudeDeg,
            decimalYear
        )) {

        return result;
    }

    ModelPtr baseModel =
        CreateBaseModel();

    ModelPtr timedModel =
        CreateTimedModel();

    if (!baseModel ||
        !timedModel) {

        return result;
    }

    MAGtype_Ellipsoid ellipsoid{};
    MAGtype_Geoid geoid{};

    if (!MAG_SetDefaults(
            &ellipsoid,
            &geoid
        )) {

        return result;
    }

    MAGtype_Date date{};

    date.DecimalYear =
        decimalYear;

    date.Year =
        static_cast<int>(
            std::floor(decimalYear)
        );

    MAGtype_CoordGeodetic geodetic{};

    geodetic.phi =
        latitudeDeg;

    geodetic.lambda =
        NormalizeLongitude(
            longitudeDeg
        );

    geodetic.HeightAboveEllipsoid =
        0.0;

    geodetic.HeightAboveGeoid =
        0.0;

    geodetic.UseGeoid =
        0;

    MAGtype_CoordSpherical spherical{};

    if (!MAG_GeodeticToSpherical(
            ellipsoid,
            geodetic,
            &spherical
        )) {

        return result;
    }

    if (!MAG_TimelyModifyMagneticModel(
            date,
            baseModel.get(),
            timedModel.get()
        )) {

        return result;
    }

    MAGtype_GeoMagneticElements elements{};

    if (!MAG_Geomag(
            ellipsoid,
            spherical,
            geodetic,
            timedModel.get(),
            &elements
        )) {

        return result;
    }

    if (!std::isfinite(elements.Decl) ||
        !std::isfinite(elements.Decldot)) {

        return result;
    }

    result.valid = true;

    result.declinationDeg =
        elements.Decl;

    result.annualChangeDegPerYear =
        elements.Decldot;

    return result;
}

}
}
