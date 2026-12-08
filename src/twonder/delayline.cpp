/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *
 *                                                                                   *
 *  WONDER - Wave field synthesis Of New Dimensions of Electronic music in Realtime  *
 *  http://swonder.sourceforge.net                                                   *
 *                                                                                   *
 *                                                                                   *
 *  Technische Universität Berlin, Germany                                           *
 *  Audio Communication Group                                                        *
 *  www.ak.tu-berlin.de                                                              *
 *  Copyright 2006-2008                                                              *
 *                                                                                   *
 *                                                                                   *
 *  This program is free software; you can redistribute it and/or modify             *
 *  it under the terms of the GNU General Public License as published by             *
 *  the Free Software Foundation; either version 2 of the License, or                *
 *  (at your option) any later version.                                              *
 *                                                                                   *
 *  This program is distributed in the hope that it will be useful,                  *
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of                   *
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the                    *
 *  GNU General Public License for more details.                                     *
 *                                                                                   *
 *  You should have received a copy of the GNU General Public License                *
 *  along with this program; if not, write to the Free Software                      *
 *  Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA 02111-1307, USA.       *
 *                                                                                   *
 * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "delayline.h"

#include <cmath>

#include "delaycoeff.h"

DelayLine::DelayLine(float maxDelay) : maxDelay(maxDelay), writePos(0), readPosF(0.0) {
    lineLength  = 65536;
    lineLengthF = ((float)lineLength) - 0.5;

    // create new array of fixed length and initialize all values with 0.0
    line = new float[lineLength];

    for (int i = 0; i < lineLength; ++i) {
        line[i] = 0.0;
    }
}

DelayLine::~DelayLine() {
    delete[] line;
}

void DelayLine::put(float* samples, unsigned int nsamples) {
    // XXX: maybe use memcpy... or std::copy
    for (unsigned int i = 0; i < nsamples; ++i) {
        line[writePos] = samples[i];
        ++writePos;

        // wrap around if end of buffer is reached
        if (writePos >= lineLength) {
            writePos = 0;
        }
    }
}

// This Function does a linear interpolation between the Coefficients during the
// rendering. So this is basically able to implement movements of sources. Note that the
// resampling algorithm implemented here is bad. no samplevalue interpolation.

void DelayLine::get(DelayCoeff& coeff0, DelayCoeff& coeff1, float* samples,
                    unsigned int nsamples) {
    // calculate starting position
    readPosF = writePos - coeff0.getSampleDelay(maxDelay) - nsamples;

    // wrap around backwards if beginning of buffer is reached
    if (readPosF <= -1.0) {
        readPosF += lineLength;
    }

    // actually this should never happen
    if ((readPosF <= -1.0) || (readPosF >= lineLength)) {
        // prevent crash, audible clicks are better than complete failure
        readPosF = 0;
    }

    float readPosStepSize =
        1.0
        - (((coeff1.getSampleDelay(maxDelay)) - coeff0.getSampleDelay(maxDelay))
           / (nsamples));

    float factor       = coeff0.getFactor();
    float factorsDelta = (coeff1.getFactor() - coeff0.getFactor()) / (nsamples - 1);

    for (unsigned int i = 0; i < nsamples; ++i) {
        samples[i] += line[(unsigned int)(readPosF + 0.5)] * factor;

        readPosF += readPosStepSize;
        factor += factorsDelta;

        if (readPosF >= lineLengthF) {
            readPosF -= lineLength;
        }
        if (readPosF <= -1.0) {
            readPosF += lineLength;
        }
    }
}

// Linear amplitude interpolation.
// Crossfade between the delay positions.

void DelayLine::getFadej(DelayCoeff& coeff0, DelayCoeff& coeff1, float* samples,
                         unsigned int nsamples) {
    int c0delay = coeff0.getSampleDelayRounded(maxDelay);
    int c1delay = coeff1.getSampleDelayRounded(maxDelay);

    float factor0 = coeff0.getFactor();
    float factor1 = coeff1.getFactor();

    int readPos0 = writePos - nsamples - c0delay;

    if (readPos0 < 0) {
        readPos0 += lineLength;
    }

    if ((readPos0 < 0) || (readPos0 >= lineLength)) {
        // prevent crash, audible clicks are better than complete failure
        readPos0 = 0;
    }

    int readPos1 = writePos - nsamples - c1delay;

    if (readPos1 < 0) {
        readPos1 += lineLength;
    }

    if ((readPos1 < 0) || (readPos1 >= lineLength)) {
        // prevent crash, audible clicks are better than complete failure
        readPos1 = 0;
    }

    // if no crossfade is needed, don't do it
    if (c0delay == c1delay) {
        for (unsigned int i = 0; i < nsamples; ++i) {
            samples[i] += line[readPos0] * factor0;
            ++readPos0;

            if (readPos0 >= lineLength) {
                readPos0 = 0;
            }
        }
    } else {  // we need a crossfade
        for (unsigned int i = 0; i < nsamples; ++i) {
            // actual sample value is sum of time-shifted, scaled and faded input samples
            // fade out is achieved via reversal of fade in
            samples[i] += line[readPos0] * factor0 * fadeIn3dB[nsamples - i - 1];
            samples[i] += line[readPos1] * factor1 * fadeIn3dB[i];

            ++readPos0;
            ++readPos1;

            if (readPos0 >= lineLength) {
                readPos0 = 0;
            }

            if (readPos1 >= lineLength) {
                readPos1 = 0;
            }
        }
    }
}

float* DelayLine::fadeIn3dB = nullptr;

void DelayLine::initFadeBuffers(const unsigned int blockSize) {
    fadeIn3dB = new float[blockSize];

    float stepSize = 1.0 / (blockSize - 1);

    for (unsigned int i = 0; i < blockSize; i++) {
        fadeIn3dB[i] = sqrt(i * stepSize);
    }
}
