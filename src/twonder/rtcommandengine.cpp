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

#include "rtcommandengine.h"

#include <algorithm>
#include <memory>

RTCommandEngine::RTCommandEngine() = default;

RTCommandEngine::~RTCommandEngine() = default;

void RTCommandEngine::put(std::unique_ptr<Command> command) {
    commandQueue.put(std::move(command));
    freeQueue.flush();
}

void RTCommandEngine::mergeIncomingCommands() {
    while(CommandList* queuedCommandList = commandQueue.get()) {
        // merge the queued commands into accumulatedCommands
        // merge the commands queued up from the non-RT thread into accumulatedCommands
        // position in the list is determined by timestamp (earlier commands come first)
        accumulatedCommands.merge(*queuedCommandList, [](const auto& a, const auto& b) {
            return a->getTimeStamp() < b->getTimeStamp();
        });

        // queuedCommandList is empty now. Reuse it to send the executed commands back
        // to the non-RT thread, on which the it (together with its contents) will be
        // deleted splice() only relinks nodes, so nothing is allocated or freed here.
        queuedCommandList->splice(queuedCommandList->end(), commandsToBeFreed);
        freeQueue.put(queuedCommandList);
    }
}

CommandList* RTCommandEngine::getDueCommands(TimeStamp timeStamp) {
    auto firstNotDue = std::find_if(
        accumulatedCommands.cbegin(), accumulatedCommands.cend(),
        [&timeStamp](const auto& a) { return !(a->getTimeStamp() < timeStamp); });

    if(firstNotDue == accumulatedCommands.cbegin()) {
        // none of the queued up commands are due yet
        return nullptr;
    }

    // currently, returnValueList holds either
    // - nothing
    // - or all commands that are due but have not yet been executed
    // add all new due commands at the end of returnValueList
    returnValueList.splice(returnValueList.cend(), accumulatedCommands,
                           accumulatedCommands.cbegin(), firstNotDue);
    return &returnValueList;
}

void RTCommandEngine::scheduleCommandListForDeletion(CommandList* commandList) {
    commandsToBeFreed.splice(commandsToBeFreed.end(), *commandList);
}

void RTCommandEngine::evaluateCommands(TimeStamp timeStamp) {
    mergeIncomingCommands();

    CommandList* dueCommands = getDueCommands(timeStamp);
    if(!dueCommands) {
        return;
    }

    for(const auto& command : *dueCommands) {
        command->execute();
    }
    scheduleCommandListForDeletion(dueCommands);
}
