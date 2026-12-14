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

#include "twonder_config.h"

#include <getopt.h>
#include <libxml++/document.h>
#include <libxml++/exceptions/validity_error.h>
#include <libxml++/nodes/element.h>
#include <libxml++/parsers/domparser.h>
#include <libxml++/validators/dtdvalidator.h>
#include <yaml-cpp/yaml.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

#include "config.h"
#include "wonder_path.h"

TwonderConfig* twonderConf = nullptr;

#define INIT_FROM_ENV(target_var, env_var, default_val) \
    target_var = std::getenv(env_var);                  \
    if(target_var == nullptr) target_var = default_val;

namespace {

// parses a port number (0-65535) from a command line argument or environment variable.
// name is only used for the error message.
int parsePort(const char* value, const std::string& name) {
    const std::string error  = "invalid port for " + name + ": '" + value
                               + "' (must be a number from 0 to 65535)";
    std::size_t parsedLength = 0;
    int port                 = 0;
    try {
        port = std::stoi(value, &parsedLength);
    } catch(const std::logic_error&) {
        // std::invalid_argument (not a number) or std::out_of_range (doesn't fit an int)
        throw std::runtime_error(error);
    }
    // reject trailing garbage like "58200abc"
    if(value[parsedLength] != '\0' || port < 0 || port > 65535) {
        throw std::runtime_error(error);
    }
    return port;
}

// reads a port from the environment variable envVar, or returns defaultPort if unset
int portFromEnv(const char* envVar, int defaultPort) {
    const char* value = std::getenv(envVar);
    return value ? parsePort(value, envVar) : defaultPort;
}

}  // namespace

TwonderConfig::TwonderConfig(int argc, char* argv[]) {
    verbose = false;

    twonderConfigfile  = join(CONFIG_DIR, "twonder_config.xml");
    speakersConfigfile = join(CONFIG_DIR, "twonder_speakerarray.xml");
    roomConfigfile     = join(CONFIG_DIR, "room.yml");
    dtdDir             = join(DATA_DIR, "dtd");

    jackName  = "twonder";  // JACK client name
    name      = "twonder";  // Client name for cwonder registration
    noSources = 0;          // Number of sources

    planeComp = 0.2;  // XXX: Empirical value, might need tweaking!

    INIT_FROM_ENV(cwonderHost, "CWONDER_IP", "127.0.0.1");

    multicastPort = portFromEnv("MULTICAST_PORT", 58300);
    INIT_FROM_ENV(multicastGroup, "MULTICAST_GROUP", nullptr);

    cwonderPort   = portFromEnv("CWONDER_PORT", 58100);
    listeningPort = portFromEnv("LISTEN_PORT", 0);

    sampleRate = 44100;  // In Hz
    soundSpeed = 340.0;  // In meters per second

    negDelayInit       = 20.0;  // In meters (for focused sources)
    auto neg_delay_env = std::getenv("NEG_DELAY");
    if(neg_delay_env != nullptr) {
        negDelayInit = std::stof(neg_delay_env);
    }

    ioMode = IOM_NORMAL;

    reference       = 0.0;
    focusLimit      = 0.0;
    focusMargin     = 0.0;
    speakerDistance = 0.0;

    parseArgs(argc, argv);

    // get cwonders osc address
    cwonderAddr = lo_address_new(cwonderHost, std::to_string(cwonderPort).c_str());
}

TwonderConfig::~TwonderConfig() {
    if(cwonderAddr) {
        lo_address_free(cwonderAddr);
        cwonderAddr = nullptr;
    }
}

void TwonderConfig::parseArgs(int argc, char* argv[]) {
    int c;

    while(true) {
        int option_index                    = 0;
        static struct option long_options[] = {
            {"configfile", required_argument, nullptr, 'c'},
            {"speakerfile", required_argument, nullptr, 's'},
            {"roomfile", required_argument, nullptr, 'r'},
            {"dtddir", required_argument, nullptr, 'd'},
            {"jackname", required_argument, nullptr, 'j'},
            {"name", required_argument, nullptr, 'n'},
            {"listeningport", required_argument, nullptr, 'o'},
            {"multicastgroup", required_argument, nullptr, 'g'},
            {"multicastport", required_argument, nullptr, 't'},
            {"cwonderhost", required_argument, nullptr, 'i'},
            {"cwonderport", required_argument, nullptr, 'p'},
            {"planecomp", required_argument, nullptr, 'm'},
            {"verbose", no_argument, nullptr, 'v'},
            {"negdelay", required_argument, nullptr, 1},
            {"speedofsound", required_argument, nullptr, 2},
            {"alwaysout", no_argument, nullptr, 3},
            {"alwaysin", no_argument, nullptr, 4},
            {"help", no_argument, nullptr, 'h'},
            {nullptr, 0, nullptr, 0}};

        c = getopt_long(argc, argv, "c:s:r:d:j:n:o:g:t:i:p:m:vh", long_options,
                        &option_index);

        if(c == -1) {
            break;
        }

        switch(c) {
        case 'c':
            twonderConfigfile = optarg;
            break;

        case 's':
            speakersConfigfile = optarg;
            break;

        case 'r':
            roomConfigfile = optarg;
            break;

        case 'd':
            dtdDir = optarg;
            break;

        case 'j':
            jackName = optarg;
            break;

        case 'n':
            name = optarg;
            break;

        case 'o':
            listeningPort = parsePort(optarg, "--listeningport");
            break;

        case 'g':
            multicastGroup = optarg;
            break;

        case 't':
            multicastPort = parsePort(optarg, "--multicastport");
            break;

        case 'i':
            cwonderHost = optarg;
            break;

        case 'p':
            cwonderPort = parsePort(optarg, "--cwonderport");
            break;

        case 'm': {
            float temp = atof(optarg);

            if(temp >= 0.0 && temp <= 1.0) {
                planeComp = temp;
            } else {
                std::cerr
                    << "Invalid value for argument --planecomp (-m), must be [0.0, 1.0]."
                    << std::endl;
            }
        } break;

        case 'v':
            verbose = true;
            break;

        case 1:
            negDelayInit = atof(optarg);
            break;

        case 2:
            soundSpeed = atof(optarg);
            break;

        case 3:
            ioMode = IOM_ALWAYSOUT;
            break;

        case 4:
            ioMode = IOM_ALWAYSIN;
            break;

        case 'h':
            printf(
                "\ntwonder's commandline arguments:\n"
                "--configfile,    -c (path to twonder's config file)\n"
                "--speakerfile,   -s (path to twonder's speaker file)\n"
                "--roomfile,      -r (path to the room file, default " CONFIG_DIR
                "/room.yml)\n"
                "--dtddir,        -d (directory containing the .dtd files, "
                "default " DATA_DIR
                "/dtd)\n"
                "--jackname,      -j (name with which twonder registers with jack)\n"
                "--name,          -n (name with which twonder registers with cwonder)\n"
                "--listeningport, -o (port where twonder listens, default is 58200)\n"
                "--multicastgroup,-g (multicast group to join)\n"
                "--multicastport, -t (port where twonder listens for multicast "
                "messages)\n"
                "--cwonderhost,   -i (ip-address where cwonder is running)\n"
                "--cwonderport,   -p (port where cwonder can be reached)\n"
                "--planecomp,     -m (factor to compensate for the fact that planewaves "
                "are louder than point sources)\n"
                "--verbose,       -v (print output to terminal)\n"
                "--negdelay          (initital maximum negative delay in meters)\n"
                "--speedofsound      (in meters per second)\n"
                "--alwaysin          (sound is always rendered as focused source)\n"
                "--alwaysout         (sound is always rendered as not focused source)\n"
                "--help,          -h \n\n");
            exit(EXIT_SUCCESS);

        case '?':
            break;

        default:
            printf("?? getopt returned character code 0%o ??\n", c);
        }
    }

    if(optind < argc) {
        printf("non-option ARGV-elements: ");

        while(optind < argc) {
            printf("%s ", argv[optind++]);
        }

        printf("\n");

        exit(EXIT_FAILURE);
    }
}

int TwonderConfig::readConfig() {
    // check if file exist
    std::ifstream fin(twonderConfigfile.c_str(), std::ios_base::in);

    if(!fin.is_open()) {
        return 1;  // file does not exist
    }

    fin.close();

    // Read the Dom representation from the xml-file
    try {
        xmlpp::DomParser parser;
        parser.set_substitute_entities();
        parser.parse_file(twonderConfigfile);

        if(parser) {
            xmlpp::Node* root = parser.get_document()->get_root_node();

            if(root) {
                // validate the current dom representation but first find the dtd
                const std::string dtdPath = join(dtdDir, "twonder_config.dtd");
                fin.open(dtdPath, std::ios_base::in);

                if(!fin.is_open()) {
                    return 2;  // dtd file does not exist
                }

                try {
                    xmlpp::DtdValidator validator(dtdPath.c_str());
                    validator.validate(parser.get_document());
                    //// std::cout << "[V-wonderconfig] Validation successfull" <<
                    /// std::endl << std::endl;
                } catch(const xmlpp::validity_error& ex) {
                    //// std::cout << "[V-wonderconfig] Error validating the document"<<
                    /// std::endl / << ex.what() << std::endl << std::endl;
                    return 3;  /// dtd error
                }

                getFocus(root);
                getSpeakers(root);
            }
        }
    } catch(const std::exception& ex) {
        //// cout << "Exception caught: " << ex.what() << endl;
        return 4;  // xml error
    }

    return 0;
}

void TwonderConfig::getFocus(xmlpp::Node* node) {
    auto nset = node->find("/twonder_config/focus");

    if(nset.size() > 0) {
        if(const xmlpp::Element* nodeElement =
               dynamic_cast<const xmlpp::Element*>(*nset.begin())) {
            for(auto const& attribute : nodeElement->get_attributes()) {
                Glib::ustring nodeName = attribute->get_name();

                std::stringstream ss(attribute->get_value());

                if(nodeName == "limit") {
                    ss >> focusLimit;
                } else if(nodeName == "margin") {
                    ss >> focusMargin;
                }
            }
        }
    }
}

void TwonderConfig::getSpeakers(xmlpp::Node* node) {
    auto nset = node->find("/twonder_config/speakers");

    if(nset.size() > 0) {
        if(const xmlpp::Element* nodeElement =
               dynamic_cast<const xmlpp::Element*>(*nset.begin())) {
            for(auto const& attribute : nodeElement->get_attributes()) {
                Glib::ustring nodeName = attribute->get_name();

                std::stringstream ss(attribute->get_value());

                if(nodeName == "reference") {
                    ss >> reference;
                } else if(nodeName == "distance") {
                    ss >> speakerDistance;
                }
            }
        }
    }
}

void TwonderConfig::readRoomConfig() {
    YAML::Node root;
    try {
        root = YAML::LoadFile(roomConfigfile);
    } catch(const YAML::BadFile&) {
        throw std::runtime_error("room file " + roomConfigfile
                                 + " does not exist or cannot be read");
    } catch(const YAML::Exception& ex) {
        throw std::runtime_error("room file " + roomConfigfile
                                 + " is not valid YAML: " + ex.what());
    }

    const YAML::Node room = root["room"];
    if(!room.IsMap()) {
        throw std::runtime_error("room file " + roomConfigfile
                                 + " has no 'room' section");
    }

    renderPolygon.clear();

    const YAML::Node polygon = room["room_polygon"];
    if(!polygon) {
        return;  // optional, main() warns if no polygon is present
    }

    try {
        if(!polygon.IsSequence()) {
            throw std::runtime_error("'room_polygon' must be a list of [x, y, z] points");
        }
        for(const auto& point : polygon) {
            if(!point.IsSequence() || point.size() != 3) {
                throw std::runtime_error("polygon vertex at line "
                                         + std::to_string(point.Mark().line + 1)
                                         + " must be a list [x, y, z]");
            }
            renderPolygon.emplace_back(point[0].as<float>(), point[1].as<float>(),
                                       point[2].as<float>());
        }
        if(renderPolygon.size() < 3) {
            throw std::runtime_error("'room_polygon' needs at least 3 vertices");
        }
    } catch(const YAML::Exception& ex) {
        throw std::runtime_error("room file " + roomConfigfile + ": " + ex.what());
    } catch(const std::runtime_error& ex) {
        throw std::runtime_error("room file " + roomConfigfile + ": " + ex.what());
    }
}
