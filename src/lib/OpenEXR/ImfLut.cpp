//
// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) Contributors to the OpenEXR Project.
//

//-----------------------------------------------------------------------------
//
//	Lookup tables for efficient application
//	of half --> half functions to pixel data,
//	and some commonly applied functions.
//
//-----------------------------------------------------------------------------

#include "ImfLut.h"
#include "Iex.h"

#include <math.h>

OPENEXR_IMF_INTERNAL_NAMESPACE_SOURCE_ENTER

void
HalfLut::apply (half* data, int nData, int stride) const
{
    while (nData)
    {
        *data = _lut (*data);
        data += stride;
        nData -= 1;
    }
}

void
HalfLut::apply (
    const Slice& data, const IMATH_NAMESPACE::Box2i& dataWindow) const
{
    if (data.type != HALF)
        THROW (IEX_NAMESPACE::ArgExc, "Slice type is not HALF.");

    if (data.xSampling <= 0 || data.ySampling <= 0)
        THROW (IEX_NAMESPACE::ArgExc, "Slice sampling rates must be positive.");

    if (dataWindow.min.x > dataWindow.max.x ||
        dataWindow.min.y > dataWindow.max.y)
        THROW (IEX_NAMESPACE::ArgExc, "Invalid data window.");

    if (dataWindow.min.x % data.xSampling != 0 ||
        dataWindow.min.y % data.ySampling != 0 ||
        (dataWindow.max.x - dataWindow.min.x + 1) % data.xSampling != 0 ||
        (dataWindow.max.y - dataWindow.min.y + 1) % data.ySampling != 0)
        THROW (
            IEX_NAMESPACE::ArgExc,
            "Data window is incompatible with slice sampling rates.");

    char* base = data.base + data.yStride * (dataWindow.min.y / data.ySampling);

    for (int y = dataWindow.min.y; y <= dataWindow.max.y; y += data.ySampling)
    {
        char* pixel = base + data.xStride * (dataWindow.min.x / data.xSampling);

        for (int x = dataWindow.min.x; x <= dataWindow.max.x;
             x += data.xSampling)
        {
            *(half*) pixel = _lut (*(half*) pixel);
            pixel += data.xStride;
        }

        base += data.yStride;
    }
}

void
RgbaLut::apply (Rgba* data, int nData, int stride) const
{
    while (nData)
    {
        if (_chn & WRITE_R) data->r = _lut (data->r);

        if (_chn & WRITE_G) data->g = _lut (data->g);

        if (_chn & WRITE_B) data->b = _lut (data->b);

        if (_chn & WRITE_A) data->a = _lut (data->a);

        data += stride;
        nData -= 1;
    }
}

void
RgbaLut::apply (
    Rgba*                         base,
    int                           xStride,
    int                           yStride,
    const IMATH_NAMESPACE::Box2i& dataWindow) const
{
    base += static_cast<ptrdiff_t> (dataWindow.min.y) * yStride;

    for (int y = dataWindow.min.y; y <= dataWindow.max.y; ++y)
    {
        Rgba* pixel =
            base + static_cast<ptrdiff_t> (dataWindow.min.x) * xStride;

        for (int x = dataWindow.min.x; x <= dataWindow.max.x; ++x)
        {
            if (_chn & WRITE_R) pixel->r = _lut (pixel->r);

            if (_chn & WRITE_G) pixel->g = _lut (pixel->g);

            if (_chn & WRITE_B) pixel->b = _lut (pixel->b);

            if (_chn & WRITE_A) pixel->a = _lut (pixel->a);

            pixel += xStride;
        }

        base += yStride;
    }
}

half
round12log (half x)
{
    const float middleval = pow (2.0, -2.5);
    int         int12log;

    if (x <= 0) { return 0; }
    else
    {
        int12log = int (2000.5 + 200.0 * log (x / middleval) / log (2.0));

        if (int12log > 4095) int12log = 4095;

        if (int12log < 1) int12log = 1;
    }

    return middleval * pow (2.0, (int12log - 2000.0) / 200.0);
}

OPENEXR_IMF_INTERNAL_NAMESPACE_SOURCE_EXIT
