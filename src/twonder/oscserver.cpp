/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *
 *                                                                                   *
 *  WONDER - Wave field synthesis Of New Dimensions of Electronic music in Realtime  *
 *  http://swonder.sourceforge.net                                                   *
 *                                                                                   *
 *                                                                                   *
 *  Technische Universit�t Berlin, Germany                                           *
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

#include "oscserver.h"

#include <iostream>
#include <stdexcept>

OSCServer::OSCServer(int port, std::optional<MulticastConfig> multicast)
    : serverThread(port, err_handler) {
    if(!serverThread.is_valid()) {
        throw std::runtime_error("could not create OSC server on port "
                                 + std::to_string(port)
                                 + ", maybe another server is already using this port?");
    }

    if(multicast) {
        std::cout << "Joining Multicast group " << multicast->group << " on port "
                  << multicast->port << std::endl;

        // lo::ServerThread can be neither copied nor moved, so it has to be
        // constructed in place
        multicastServerThread.emplace(multicast->group, multicast->port, nullptr, nullptr,
                                      err_handler);
        if(!multicastServerThread->is_valid()) {
            throw std::runtime_error("could not join multicast group " + multicast->group
                                     + " on port " + std::to_string(multicast->port));
        }
    }
}

void OSCServer::start() {
    serverThread.start();
    if(multicastServerThread) {
        multicastServerThread->start();
    }
}

void OSCServer::stop() {
    serverThread.stop();
    if(multicastServerThread) {
        multicastServerThread->stop();
    }
}

void OSCServer::addMethod(const char* path, const char* types, lo_method_handler h,
                          void* user_data) {
    serverThread.add_method(path, types, h, user_data);
    if(multicastServerThread) {
        multicastServerThread->add_method(path, types, h, user_data);
    }
}

void OSCServer::send(lo_address addr, const char* path, const char* types,
                     const char* value) {
    lo::Address a(addr, false);
    a.send_from(serverThread, path, types, value);
}

void OSCServer::err_handler(int num, const char* msg, const char* where) {
    std::cout << "Error " << num << " while creating server in function " << where << ": "
              << msg << std::endl;
}
