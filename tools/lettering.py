"""A hand-lettered 5x7 arcade font. Extra ink on the right for the display face."""
from pixels import Surface, output_page

rows = {
    "A":"0e11111f111111", "B":"1e11111e11111e", "C":"0f10101010100f",
    "D":"1e11111111111e", "E":"1f10101e10101f", "F":"1f10101e101010",
    "G":"0f10101711110f", "H":"1111111f111111", "I":"1f04040404041f",
    "J":"0702020212120c", "K":"11121418141211", "L":"1010101010101f",
    "M":"111b1515111111", "N":"11191915131311", "O":"0e11111111110e",
    "P":"1e11111e101010", "Q":"0e11111115120d", "R":"1e11111e141211",
    "S":"0f10100e01011e", "T":"1f040404040404", "U":"1111111111110e",
    "V":"11111111110a04", "W":"11111115151b11", "X":"11110a040a1111",
    "Y":"1111110a040404", "Z":"1f01020408101f",
    "0":"0e11131519110e","1":"040c040404040e","2":"1e01010e10101f",
    "3":"1e01010e01011e","4":"02060a121f0202","5":"1f10101e01011e",
    "6":"0e10101e11110e","7":"1f010204080808","8":"0e11110e11110e",
    "9":"0e11110f01010e","?":"0e110102040004","!":"04040404040004",
    ".":"00000000000c0c",",":"00000000000c08","'":"04040800000000",
    "+":"0004041f040400","-":"0000001f000000","/":"01010204081010",
    ":":"000c0c000c0c00","%":"19190204081313","<":"01020408040201",
    ">":"10080402040810","=":"00001f001f0000","#":"0a0a1f0a1f0a0a",
    "$":"040f140e051e04","*":"00150e1f0e1500","&":"0c12140c15120d",
    '"':"0a0a0000000000","(":"02040808080402",")":"08040202020408",
    "[":"0e08080808080e","]":"0e02020202020e",
}
def start_art():
    # 7x8 display alphabet with an amber bevel and a dark keyline.
    glyphs = {
        "P":"7e6363637e606060", "R":"7e6363637e6c6663",
        "E":"7f60607e6060607f", "S":"3e63603e0303633e",
        "T":"7f7f1c1c1c1c1c1c", "A":"1c3663637f636363",
    }
    sign=Surface(180,24)
    shape=Surface(180,24)
    for i,ch in enumerate("PRESSSTART"):
        x=6+16*i+(10 if i>=5 else 0)
        for y,bits in enumerate(bytes.fromhex(glyphs[ch])):
            for u in range(7):
                if bits & (64>>u):
                    shape.rect(x+u*2,3+y*2,2,2,1)
    for y in range(3,19):
        for x in range(180):
            if shape.get(x,y):
                sign.rect(x,y+1,2,2,0xb02a26)
    sign=sign.outlined(0x110f32).outlined(0x110f32)
    gold=[0xfff593,0xfff377,0xffef56,0xffe83b,0xffde2a,0xffd226,0xffc020,0xffb21e]
    for y in range(3,19):
        for x in range(180):
            if not shape.get(x,y): continue
            c=gold[(y-3)//2]
            if not shape.get(x,y+1): c=0xff8421
            if not shape.get(x,y-1): c=0xfffee7
            sign.dot(x,y,c)
    return sign

if __name__ == "__main__":
    canvas = Surface(256,80)
    for ch, seq in rows.items():
        assert len(seq) == 14
        n = ord(ch) - 32
        for y, row in enumerate(bytes.fromhex(seq)):
            for x in range(5):
                if row & (16 >> x):
                    u = (n % 32) * 8
                    v = (n // 32) * 8
                    canvas.dot(u+x,v+y,0x808080)
                    canvas.rect(u+x,v+y+32,2,1,0x808080)
    canvas.paste(start_art(),0,48)
    output_page('ui',256,80,canvas.data)
