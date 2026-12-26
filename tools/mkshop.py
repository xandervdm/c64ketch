#!/usr/bin/env python3
"""mkshop.py - makes the example tables of the shop: samples/shop/excust.dbf, exart.dbf, exinv.dbf, exline.dbf and expay.dbf. All names and numbers are invented.
The fields must be those of samples/shop/makeall.prg (tests/session.py checks that)."""
import datetime, os, struct
from decimal import Decimal as D, ROUND_HALF_UP

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CUSTOMER = [('NUMBER', 'N', 6, 0), ('NAME', 'C', 30, 0), ('CONTACT', 'C', 25, 0), ('STREET', 'C', 30, 0), ('TOWN', 'C', 30, 0), ('PHONE', 'C', 18, 0),
            ('DAYS', 'N', 3, 0), ('NOTE', 'C', 40, 0), ('SINCE', 'D', 8, 0), ('LAST', 'D', 8, 0), ('OWES', 'N', 10, 2)]
ARTICLE = [('CODE', 'C', 10, 0), ('DESCR', 'C', 30, 0), ('UNIT', 'C', 6, 0), ('PRICE', 'N', 9, 2), ('COST', 'N', 9, 2), ('STOCK', 'N', 8, 2),
           ('MINIMUM', 'N', 8, 2), ('SUPPLIER', 'C', 25, 0), ('TAXED', 'L', 1, 0)]
INVOICE = [('NUMBER', 'N', 6, 0), ('KIND', 'C', 1, 0), ('DAY', 'D', 8, 0), ('CUSTNO', 'N', 6, 0), ('NAME', 'C', 30, 0), ('DUE', 'D', 8, 0), ('REF', 'C', 20, 0),
           ('NET', 'N', 10, 2), ('TAX', 'N', 10, 2), ('TOTAL', 'N', 10, 2), ('PAID', 'N', 10, 2), ('FIRST', 'N', 6, 0), ('LINES', 'N', 3, 0), ('STATE', 'C', 1, 0)]
LINE = [('KIND', 'C', 1, 0), ('NUMBER', 'N', 6, 0), ('TEXT', 'C', 47, 0), ('QTY', 'N', 8, 2), ('PRICE', 'N', 9, 2), ('ARTICLE', 'N', 5, 0)]
PAYMENT = [('INVOICE', 'N', 6, 0), ('DAY', 'D', 8, 0), ('CUSTNO', 'N', 6, 0), ('NAME', 'C', 30, 0), ('AMOUNT', 'N', 10, 2), ('HOW', 'C', 10, 0)]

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


# Quotes and invoices: kind, day, customer, reference, paid (all, part or nothing), what. D: a quote of which an invoice was made
sold = '''I|20261002|2|PO 7741|all|ROPE16 40,SHACK10 8,WORK 3
I|20261006|9||all|VARN1 2,BRUSH50 3
Q|20261008|5||D|ANTIF 6,PAINTW 4,LIFT 2,WORK 12
I|20261012|5|Quote 101|all|ANTIF 6,PAINTW 4,LIFT 2,WORK 12
I|20261015|8|Ferry 3|all|FEND20 6,ROPE12 60
I|20261021|10||all|VESTC 4,FREIGHT 1
I|20261027|18|PO 2026-118|500|DEPTH 1,RADIO 2,CHART532 3
I|20261103|14||0|BATT12 2,BILGE 1,LAMPR 1,LAMPG 1
Q|20261105|20|||VESTA 10,VESTC 6,FLARE 2,AID1 2
I|20261110|1||all|EXT2 2,AID1 1,FLARE 1
I|20261117|23||0|ROPE08 100,CLOTH 6,NEEDLE 1
I|20261124|11||all|CHAIN8 20,ANC10 1,SHACK8 6
I|20261201|4|Anna|0|BUOY30 12,ROPE12 80,FREIGHT 1
I|20261204|17||100|BILGE 2,CLEAT15 4,SCREW6 1
Q|20261209|7|||RADIO 2,COMP70 1,CHART532 4
I|20261211|2|PO 7802|0|WORK 8,ANTIF 2,BRUSH50 4
I|20261215|21||all|PAINTB 1,VARN1 1,BRUSH50 2
I|20261218|8|Ferry 1|0|FEND20 4,SHACK10 6,LIFT 1
Q|20261221|13|||VESTA 8,ROPE08 120,CLEAT15 6'''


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
cent = lambda x: x.quantize(D('0.01'), ROUND_HALF_UP)
invoices, lines, payments, next_no = [], [], [], dict(I=1001, Q=101)
for l in sold.split('\n'):
    kind, day, c, ref, paid, what = l.split('|')
    c = customers[int(c) - 1]
    first, total = len(lines) + 1, D(0)
    for w in what.split(','):
        code, n = w.split()
        i = [a[0] for a in articles].index(code)
        a = articles[i]
        lines.append([kind, str(next_no[kind]), code.ljust(10) + a[1].ljust(30) + a[2].ljust(6) + 'T', n, a[3], str(i + 1)])
        total += cent(D(n) * D(a[3]))
    tax = total - cent(total / D('1.15'))
    due = datetime.datetime.strptime(day, '%Y%m%d') + datetime.timedelta(int(c[6]) or 20)
    done = 'D' if paid == 'D' else ''
    paid = total if paid == 'all' else D(paid or 0) if kind == 'I' else D(0)
    invoices.append([str(next_no[kind]), kind, day, c[0], c[1], due.strftime('%Y%m%d'), ref, str(total - tax), str(tax), str(total), str(paid), str(first), str(len(lines) + 1 - first), done])
    if kind == 'I' and paid:                    # at once, or after 11 days
        when = datetime.datetime.strptime(day, '%Y%m%d') + datetime.timedelta(0 if total < 200 else 11)
        payments.append([str(next_no[kind]), when.strftime('%Y%m%d'), c[0], c[1], str(paid), 'Cash' if total < 200 else 'Bank'])
    next_no[kind] += 1
    if kind == 'I':
        c[9] = day
        c[10] = str(D(c[10]) + total - paid)
for name, data in ('excust', dbf(CUSTOMER, customers)), ('exart', dbf(ARTICLE, articles)), ('exinv', dbf(INVOICE, invoices)), ('exline', dbf(LINE, lines)), ('expay', dbf(PAYMENT, sorted(payments, key=lambda p: p[1]))):
    open(os.path.join(ROOT, 'samples/shop', name + '.dbf'), 'wb').write(data)
    print('%s.dbf: %d bytes' % (name, len(data)))
