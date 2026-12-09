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

#include "speaker.h"

#include <cmath>
#include <vector>

namespace {  // internal linkage

std::vector<Speaker> speakersFromSegment(const Segment& segment) {
    std::vector<Speaker> speakers;
    speakers.reserve(segment.noSpeakers);
    float cosAlpha           = 1.0;
    Vector3D speakerPosition = segment.start;
    Vector3D speakerSpacing(0.0, 0.0, 0.0);

    if(segment.noSpeakers > 1) {
        speakerSpacing = (segment.end - segment.start) * (1.0 / (segment.noSpeakers - 1));

        // Calculate energy compensation for elevations of speakers (i.e.
        // speakerSpacing[2] != 0)
        float xyLength = std::hypot(speakerSpacing[0], speakerSpacing[1]);
        float alpha    = atanf(speakerSpacing[2] / xyLength);
        cosAlpha       = cosf(alpha);
    }

    for(int i = 0; i < segment.noSpeakers; ++i) {
        speakers.emplace_back(speakerPosition, segment.normal, cosAlpha);
        speakerPosition += speakerSpacing;
    }
    return speakers;
}

}  // namespace

std::vector<Speaker> speakersFromSegmentArray(const SegmentArray& segArr) {
    std::vector<Speaker> speakers;
    for(const Segment* seg : segArr.segments) {
        auto segSpeakers = speakersFromSegment(*seg);
        speakers.insert(speakers.end(), segSpeakers.begin(), segSpeakers.end());
    }
    return speakers;
}
