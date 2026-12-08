# twonder Configuration

twonder's configuration files must be put in `/usr/local/etc/wonder`.

## Cluster configuration

`/usr/local/etc/wonder/cluster.conf` sets environment variables for the twonder
services. You should set the IP address of the controller (cwonder or OSC-Kreuz),
the JACK setup information and the negative delay length in meters for focused
sources.

```bash
CWONDER_IP='8.8.8.8';

# optionally set the port of the controller (especially relevant if using OSC-Kreuz)
CWONDER_PORT=4999

# only use these when connecting twonder to the OSC-Kreuz
# twonders will listen to multicast as well as unicast
MULTICAST_GROUP=239.2.3.11
MULTICAST_PORT=58300

# Negative delay for focused sources (in meters)
NEG_DELAY=7.585;

# Execute this command to list all devices and insert the name in the square brackets behind the "hw:" part, e.g. 'hw:Intel': cat /proc/asound/cards
JACK_DEVICE='hw:DantePCIe';

JACK_BLOCKSIZE=512;
JACK_SAMPLERATE=48000;

JACK_INPUTS=128;
JACK_OUTPUTS=128;
```

## TWonder

`twonder_config.xml` configures location specific rendering variables.
There are two variables for the rendering of focused sources.
Focus limit sets the maximum distance between virtual source and speaker.
Focus margin sets the area in which the focused source fades out.
Speaker distance sets the distance between two speakers in one speaker array.

### Speaker arrays

Each twonder instance renders one speaker array file. The start scripts launch one
instance per file matching `/usr/local/etc/wonder/twonder/speaker-positions/twonder_*`.
These files describe the position and direction of the speaker segments.

normalx, normaly, normalz set the normal unit vector in the direction of the speakers.
The `id` and `winwidth` attributes are required by the DTD but ignored by twonder.

```xml
<?xml version="1.0"?>

<!DOCTYPE speakerarray SYSTEM "twonder_speakerarray.dtd">

<speakerarray>
	<segment id="1" numspeak="8" winwidth="0" startx="0.055" starty="3.023" startz="1.400" endx="0.755" endy="3.023" endz="1.400" normalx="0.000" normaly="-1.000" normalz="0" />
	<segment id="2" numspeak="8" winwidth="0" startx="0.865" starty="3.023" startz="1.400" endx="1.565" endy="3.023" endz="1.400" normalx="0.000" normaly="-1.000" normalz="0" />
</speakerarray>
```

