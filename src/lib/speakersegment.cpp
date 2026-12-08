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
#include <libxml++/exceptions/validity_error.h>
#include <libxml++/nodes/element.h>
#include <libxml++/parsers/domparser.h>
#include <libxml++/validators/dtdvalidator.h>

#include <exception>
#include <fstream>
#include <sstream>

#include "wonder_path.h"

Segment::Segment(xmlpp::Node* node) : noSpeakers(0) {
    if (const xmlpp::Element* nodeElement = dynamic_cast<const xmlpp::Element*>(node)) {
        for (auto const& attribute : nodeElement->get_attributes()) {
            Glib::ustring name = attribute->get_name();
            std::istringstream is(attribute->get_value());

            if (name == "numspeak") {
                is >> noSpeakers;
            } else if (name == "startx") {
                is >> start[0];
            } else if (name == "starty") {
                is >> start[1];
            } else if (name == "startz") {
                is >> start[2];
            } else if (name == "endx") {
                is >> end[0];
            } else if (name == "endy") {
                is >> end[1];
            } else if (name == "endz") {
                is >> end[2];
            } else if (name == "normalx") {
                is >> normal[0];
            } else if (name == "normaly") {
                is >> normal[1];
            } else if (name == "normalz") {
                is >> normal[2];
            }
        }
    }
}

SegmentArray::SegmentArray(std::string fileName, std::string dtdDir) {
    if (readFromFile(fileName, dtdDir) != 0) {
        throw std::exception();
    }
}

SegmentArray::~SegmentArray() {
    for (Segment* segment : segments) {
        delete segment;
    }
}

int SegmentArray::readFromFile(std::string fileName, std::string dtdDir) {
    // check if the file exist
    std::ifstream fin(fileName.c_str(), std::ios_base::in);

    if (!fin.is_open()) {
        return 1;  // file does not exist
    }

    fin.close();

    try {
        xmlpp::DomParser parser;
        parser.set_substitute_entities();
        parser.parse_file(fileName);

        if (parser) {
            xmlpp::Node* root = parser.get_document()->get_root_node();

            if (root) {
                // validate the current dom representation, but first find the dtd
                std::string dtdPath = join(dtdDir, "twonder_speakerarray.dtd");
                fin.open(dtdPath.c_str(), std::ios_base::in);

                if (!fin.is_open()) {
                    return 2;  // dtd file does not exist
                }

                try {
                    xmlpp::DtdValidator validator(dtdPath.c_str());
                    validator.validate(parser.get_document());
                }
                catch (const xmlpp::validity_error& ex) {
                    return 3;  // dtd error
                }

                for (auto& node : root->find("/speakerarray/segment")) {
                    segments.push_back(new Segment(node));
                }
            }
        }
    }
    catch (const std::exception& ex) {
        return 4;  // xml error
    }

    return 0;
}
