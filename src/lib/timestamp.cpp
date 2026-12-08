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

#include "timestamp.h"

int TimeStamp::sampleRate = 0;

void TimeStamp::initSampleRate(int newSampleRate) {
    sampleRate = newSampleRate;
}

TimeStamp::TimeStamp(wonder_frames_t time) : time(time) {
}

TimeStamp::TimeStamp(float sec) {
    time = wonder_frames_t(sec * sampleRate);
}

wonder_frames_t TimeStamp::getTime() const {
    return time;
}

bool TimeStamp::operator<(TimeStamp const& other) const {
    if (this->time < other.time) {
        if (other.time < (this->time + (WONDER_MAX_FRAMES / 2))) {
            return true;
        }
    } else {
        if (this->time > (other.time - (WONDER_MAX_FRAMES / 2))) {
            return true;
        }
    }

    return false;
}

TimeStamp& TimeStamp::operator-=(TimeStamp const& other) {
    if (time >= other.time) {
        time = time - other.time;
    } else {
        time = 0;
    }

    return *this;
}

bool TimeStamp::operator==(TimeStamp const& other) const {
    return time == other.time;
}
