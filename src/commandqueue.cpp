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

#include "commandqueue.h"

#include <chrono>
#include <memory>
#include <mutex>
#include <thread>
#include <utility>

//------------------------------CommandQueue----------------------------------//

CommandQueue::~CommandQueue() {
    // delete any left-over commands
    // we could also just leak them since the application is closing at this point
    while(auto commandList = get()) {
        delete commandList;
    }
}

void CommandQueue::put(std::unique_ptr<Command> command) {
    // called from non-RT thread
    // add new commands to the buffer so that they can be read on the RT thread
    CommandList* commandList = new CommandList;
    commandList->push_back(std::move(command));

    // there might be multiple OSC threads wanting to write to the JackRingBuffer
    // since the buffer is single reader, single consumer, guard access to it with a mutex
    std::lock_guard<std::mutex> guard(mutex);

    while(!buffer.write(reinterpret_cast<void*>(commandList))) {
        // if the buffer is full it means the audio thread has not read all commands yet
        // wait for a while and retry again in that case
        std::this_thread::sleep_for(std::chrono::microseconds(100));
    }
}

CommandList* CommandQueue::get() {
    return reinterpret_cast<CommandList*>(buffer.read());
}

//---------------------------end of CommandQueue------------------------------//

//--------------------------------FreeQueue-----------------------------------//

FreeQueue::~FreeQueue() {
    flush();
}

void FreeQueue::put(CommandList* commandList) {
    // called from the RT thread
    // hand CommandList back to the non-realtime side to be freed
    // if the queue is full, we have two options:
    // 1) leak the memory (RT-safe, but can lead to memory exhaustion).
    //    The chances of leaked CommandList objects exhausting our system memory are
    //    quite slim, especially since twonder is used in a context where reboots are
    //    daily.
    // 2) delete the memory (non-RT-safe)
    //    Deleting a small CommandList probably wouldn't take a long time, but it is still
    //    fundamentally a non-RT-safe operation and tools like RTSan would not allow it
    // our predecessors opted for deletion, in my personal opinion I would leak
    // but let's not rock the boat too much ;)
    // so the deletion stays

    if(!buffer.write(reinterpret_cast<void*>(commandList))) {
        delete commandList;
    }
}

CommandList* FreeQueue::get() {
    return reinterpret_cast<CommandList*>(buffer.read());
}

void FreeQueue::flush() {
    std::lock_guard<std::mutex> guard(mutex);
    while(auto commandList = get()) {
        delete commandList;
    }
}

//-----------------------------end of FreeQueue-------------------------------//
