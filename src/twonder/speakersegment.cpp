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

#include "speakersegment.h"

#include <libxml++/document.h>
#include <libxml++/nodes/element.h>
#include <libxml++/parsers/domparser.h>
#include <libxml++/validators/dtdvalidator.h>

#include <fstream>
#include <sstream>
#include <stdexcept>

#include "wonder_path.h"

Segment::Segment(xmlpp::Node* node) : noSpeakers(0) {
    if(const xmlpp::Element* nodeElement = dynamic_cast<const xmlpp::Element*>(node)) {
        for(auto const& attribute : nodeElement->get_attributes()) {
            Glib::ustring name = attribute->get_name();
            std::istringstream is(attribute->get_value());

            if(name == "numspeak") {
                is >> noSpeakers;
            } else if(name == "startx") {
                is >> start[0];
            } else if(name == "starty") {
                is >> start[1];
            } else if(name == "startz") {
                is >> start[2];
            } else if(name == "endx") {
                is >> end[0];
            } else if(name == "endy") {
                is >> end[1];
            } else if(name == "endz") {
                is >> end[2];
            } else if(name == "normalx") {
                is >> normal[0];
            } else if(name == "normaly") {
                is >> normal[1];
            } else if(name == "normalz") {
                is >> normal[2];
            }
        }
    }
}

std::vector<Segment> readSegments(const std::string& fileName,
                                  const std::string& dtdDir) {
    if(!std::ifstream(fileName)) {
        throw std::runtime_error("speaker file " + fileName
                                 + " does not exist or cannot be read");
    }
    const std::string dtdPath = join(dtdDir, "twonder_speakerarray.dtd");
    if(!std::ifstream(dtdPath)) {
        throw std::runtime_error("dtd file " + dtdPath
                                 + " does not exist or cannot be read");
    }

    xmlpp::DomParser parser;
    parser.set_substitute_entities();
    parser.parse_file(fileName);  // throws on malformed XML

    xmlpp::DtdValidator validator(dtdPath);
    validator.validate(parser.get_document());  // throws xmlpp::validity_error

    std::vector<Segment> segments;
    for(xmlpp::Node* node :
        parser.get_document()->get_root_node()->find("/speakerarray/segment")) {
        segments.emplace_back(node);
    }
    if(segments.empty()) {
        throw std::runtime_error("speaker file " + fileName + " contains no segments");
    }
    return segments;
}
