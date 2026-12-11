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

#pragma once

#include <list>
#include <memory>
#include <mutex>

#include "jackringbuffer.h"
#include "timestamp.h"

class Command {
    // base class for commands that the audio thread can execute
public:
    Command(TimeStamp timeStamp) : timeStamp{timeStamp} {};
    virtual ~Command()     = default;
    virtual void execute() = 0;
    TimeStamp getTimeStamp() const {
        return timeStamp;
    }

private:
    TimeStamp timeStamp;
};

using CommandList = std::list<std::unique_ptr<Command>>;

class CommandQueue {
public:
    ~CommandQueue();
    void put(std::unique_ptr<Command> command);
    CommandList* get();

private:
    JackRingBuffer buffer;
    std::mutex mutex;
};

class FreeQueue {
public:
    ~FreeQueue();
    void put(CommandList* commandList);
    CommandList* get();
    void flush();

private:
    JackRingBuffer buffer;
    std::mutex mutex;
};
