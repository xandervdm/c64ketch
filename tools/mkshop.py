#!/usr/bin/env python3
"""mkshop.py - makes the example tables of the shop: samples/shop/excust.dbf and exart.dbf. All names and numbers are invented.
The fields must be those of samples/shop/makeall.prg (tests/session.py checks that)."""
import os, struct

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CUSTOMER = [('NUMBER', 'N', 6, 0), ('NAME', 'C', 30, 0), ('CONTACT', 'C', 25, 0), ('STREET', 'C', 30, 0), ('TOWN', 'C', 30, 0), ('PHONE', 'C', 18, 0),
            ('DAYS', 'N', 3, 0), ('NOTE', 'C', 40, 0), ('SINCE', 'D', 8, 0), ('LAST', 'D', 8, 0), ('OWES', 'N', 10, 2)]
ARTICLE = [('CODE', 'C', 10, 0), ('DESCR', 'C', 30, 0), ('UNIT', 'C', 6, 0), ('PRICE', 'N', 9, 2), ('COST', 'N', 9, 2), ('STOCK', 'N', 8, 2),
           ('MINIMUM', 'N', 8, 2), ('SUPPLIER', 'C', 25, 0), ('TAXED', 'L', 1, 0)]

people = '''Seabird Charters|Moana Reid|12 Wharf Road|Tauranga 3110|07 555 0121|0|Wants one invoice a month|20190304
Harbour Yacht Club|Peter Walsh|1 Marina Drive|Auckland 1010|09 555 0134|30|Order number on the invoice|20180611
J. Tamihana|Jack Tamihana|48 Beach Street|Whakatane 3120|07 555 0177|0||20200115
Blue Water Fishing Ltd|Anna Kovac|7 Slipway Lane|Nelson 7010|03 555 0102|14||20191021
Miller & Sons Boatbuilders|Dave Miller|230 Foreshore Road|Whangarei 0110|09 555 0155|30|5% off rope, as agreed|20170901
S. Patel|Sunita Patel|16 Rimu Avenue|Hamilton 3204|07 555 0190|0||20210412
Coastguard Volunteers|Ruth Allen|2 Jetty Road|Gisborne 4010|06 555 0118|30||20180220
Island Ferries|Tom Becker|Ferry Building|Paihia 0200|09 555 0166|20|Phone before delivery|20190730
C. Laurent|Claire Laurent|5 Hill Terrace|Wellington 6011|04 555 0143|0||20220508
Kowhai School|The office|80 Kowhai Street|Thames 3500|07 555 0129|20|Sailing lessons|20200803
Southern Mussels Ltd|Grant Fraser|Main Road|Havelock 7100|03 555 0181|14||20181119
H. de Boer|Hans de Boer|33 Dyke Road|Foxton 4814|06 555 0137|0||20210927
Bay Kayak Hire|Lisa Moore|9 Sandspit Road|Raglan 3225|07 555 0148|0|Closed from May to August|20201105
Tern Island Lodge|Eva Lindqvist|Private Bag 4|Picton 7220|03 555 0159|20||20190216
Old Port Restaurant|Marco Bianchi|14 Customs Street|Napier 4110|06 555 0104|14|Wants brass only|20220118
W. Ng|Wendy Ng|71 Station Road|Dunedin 9016|03 555 0172|0||20230322
Lakeside Boat Repairs|Bill Harris|18 Lake Terrace|Taupo 3330|07 555 0113|30||20180514
Marine Research Centre|Dr. I. Stone|University Road|Leigh 0985|09 555 0196|30|Order number on the invoice|20190826
K. O'Connor|Kate O'Connor|6 Lighthouse Road|New Plymouth 4310|06 555 0125|0||20230710
Dolphin Watch Tours|Mere Paki|25 Esplanade|Kaikoura 7300|03 555 0168|20||20200219
A. Schmidt|Anton Schmidt|40 Ridge Road|Rotorua 3010|07 555 0184|0||20240106
Northland Oysters|Phil Grey|Bay Road|Kerikeri 0230|09 555 0111|14||20210628
Sea Scouts Troop 9|Joe Parker|Scout Hall, Reserve Rd|Porirua 5022|04 555 0139|20|Always a little short of money|20191212
R. Bennett|Rosa Bennett|3 Pier Lane|Akaroa 7520|03 555 0150|0||20240915'''
goods = '''ROPE08|Rope 8 mm, white|metre|1.95|0.92|420|100|Cordage Works
ROPE12|Rope 12 mm, white|metre|3.40|1.65|260|100|Cordage Works
ROPE16|Rope 16 mm, blue|metre|5.80|2.90|85|100|Cordage Works
CHAIN8|Chain 8 mm, galvanised|metre|12.50|6.80|64|30|Forge & Anchor
ANC05|Anchor 5 kg|each|89.00|48.00|6|3|Forge & Anchor
ANC10|Anchor 10 kg|each|149.00|82.00|2|3|Forge & Anchor
SHACK8|Shackle 8 mm, steel|each|6.95|2.60|48|20|Forge & Anchor
SHACK10|Shackle 10 mm, steel|each|9.50|3.70|15|20|Forge & Anchor
FEND15|Fender 15 x 60 cm|each|39.95|18.50|14|6|Harbour Plastics
FEND20|Fender 20 x 70 cm|each|59.95|27.00|9|6|Harbour Plastics
BUOY30|Buoy 30 cm, orange|each|45.00|21.00|11|4|Harbour Plastics
VESTA|Life jacket, adult|each|129.00|71.00|12|8|Safe Seas Ltd
VESTC|Life jacket, child|each|99.00|54.00|5|6|Safe Seas Ltd
FLARE|Flare set, coastal|set|189.00|118.00|4|3|Safe Seas Ltd
EXT2|Fire extinguisher 2 kg|each|79.00|41.00|7|4|Safe Seas Ltd
AID1|First aid kit, small boat|each|64.50|33.00|3|4|Safe Seas Ltd
COMP70|Compass 70 mm|each|119.00|66.00|5|2|Meridian Instruments
DEPTH|Depth sounder|each|349.00|215.00|2|2|Meridian Instruments
RADIO|VHF radio, hand held|each|279.00|170.00|3|2|Meridian Instruments
CHART532|Chart 532, Hauraki Gulf|each|34.00|19.00|8|3|Meridian Instruments
PAINTW|Boat paint 4 l, white|tin|118.00|64.00|10|5|Tide Coatings
PAINTB|Boat paint 4 l, navy blue|tin|118.00|64.00|3|5|Tide Coatings
ANTIF|Antifouling 4 l, red|tin|239.00|141.00|6|4|Tide Coatings
VARN1|Varnish 1 l|tin|42.00|22.50|13|6|Tide Coatings
BRUSH50|Brush 50 mm|each|8.95|3.20|40|15|Tide Coatings
SCREW6|Screws 6 x 40, box of 100|box|24.00|11.00|18|10|Fast Fixings
CLEAT15|Cleat 15 cm, brass|each|36.50|17.80|9|6|Fast Fixings
BILGE|Bilge pump 12 V|each|96.00|52.00|4|3|Volt & Vessel
BATT12|Battery 12 V, 75 Ah|each|225.00|148.00|5|3|Volt & Vessel
LAMPR|Navigation light, red|each|32.00|14.50|7|4|Volt & Vessel
LAMPG|Navigation light, green|each|32.00|14.50|6|4|Volt & Vessel
CLOTH|Sail cloth, 140 cm wide|metre|24.95|13.10|52|20|White Wing Sails
NEEDLE|Sail needles, set|set|12.95|5.10|16|5|White Wing Sails
WORK|Work in the yard|hour|85.00|0|0|0|
LIFT|Lifting a boat out or in|each|140.00|0|0|0|
FREIGHT|Freight|each|15.00|9.50|0|0|'''


def dbf(fields, rows):
    size = 1 + sum(f[2] for f in fields)
    out = struct.pack('<BBBBIHH20x', 3, 126, 12, 26, len(rows), 33 + 32 * len(fields), size)
    for n, t, l, d in fields:
        out += struct.pack('<11sc4xBB14x', n.encode(), t.encode(), l, d)
    out += b'\r'
    for r in rows:
        assert len(r) == len(fields), r
        out += b' '
        for (n, t, l, d), v in zip(fields, r):
            s = '%.*f' % (d, float(v)) if t == 'N' and v != '' else v
            assert len(s) <= l, (n, s)
            out += (s.rjust(l) if t == 'N' else s.ljust(l)).encode('cp437')
    return out + b'\x1a'


customers = []
for i, l in enumerate(people.split('\n'), 1):
    name, contact, street, town, phone, days, note, since = l.split('|')
    customers.append([str(i), name, contact, street, town, phone, days, note, since, '', '0'])
articles = [l.split('|') + ['T'] for l in goods.split('\n')]
for name, data in ('excust', dbf(CUSTOMER, customers)), ('exart', dbf(ARTICLE, articles)):
    open(os.path.join(ROOT, 'samples/shop', name + '.dbf'), 'wb').write(data)
    print('%s.dbf: %d bytes' % (name, len(data)))
