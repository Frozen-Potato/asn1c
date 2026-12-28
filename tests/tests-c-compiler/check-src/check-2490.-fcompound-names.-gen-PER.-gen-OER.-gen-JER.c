/*
 * 2490: the single values of subtype constraints (X.680 51.2) of constructed
 * types, BIT STRING, OCTET STRING, OBJECT IDENTIFIER and RELATIVE-OID, with
 * the set arithmetic of X.680 50. Each value is checked as read from XER and
 * again after each transfer syntax. An omitted DEFAULT component has its
 * value (25.12), a SET OF has no order but keeps equal elements (28.3), and
 * trailing 0 bits of a BIT STRING with named bits do not count (22.7).
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
/* cases begin */
#include <Union.h>
#include <ByName.h>
#include <Names.h>
#include <Empty.h>
#include <Except.h>
#include <Minus.h>
#include <Twice.h>
#include <Inter.h>
#include <Sized.h>
#include <SizeOr.h>
#include <NotSize.h>
#include <SizeMinus.h>
#include <OctMinus.h>
#include <Extended.h>
#include <ExtendedAdd.h>
#include <Serial.h>
#include <Sub.h>
#include <Big.h>
#include <Elements.h>
#include <Each.h>
#include <EachList.h>
#include <InnerOr.h>
#include <Bag.h>
#include <BagValue.h>
#include <BagBagValue.h>
#include <DefLeft.h>
#include <DefGiven.h>
#include <DefOther.h>
#include <OptNone.h>
#include <OptEmpty.h>
#include <DeepValue.h>
#include <SeValue.h>
#include <GrownValue.h>
#include <ChoValue.h>
#include <ChoNot.h>
#include <RecValue.h>
#include <Oct.h>
#include <OctNot.h>
#include <OctSize.h>
#include <OctBits.h>
#include <Bits.h>
#include <NamedValue.h>
#include <NamedNone.h>
#include <NamedSized.h>
#include <Oid.h>
#include <Roid.h>
#include <RealHalf.h>
#include <RealBase2.h>
#include <RealZero.h>
#include <RealMinusZero.h>
#include <RealSpecial.h>
#include <Text.h>
#include <Tuple.h>
#include <Wide.h>
#include <Times.h>
#include <Rest.h>
#include <Holder.h>
#include <Inner.h>
#include <InnerValues.h>
#include <InnerUnion.h>
#include <OfClass.h>
#include <Imported.h>
#include <ImportedValue.h>
#include <Parameterized.h>

static const struct test {
	const asn_TYPE_descriptor_t *td;
	const char *value;
	int valid;
} tests[] = {
	{&asn_DEF_Union, "<INTEGER>1</INTEGER><INTEGER>2</INTEGER><INTEGER>3</INTEGER>", 1},
	{&asn_DEF_Union, "<INTEGER>4</INTEGER>", 1},
	{&asn_DEF_Union, "<INTEGER>3</INTEGER><INTEGER>2</INTEGER><INTEGER>1</INTEGER>", 0},
	{&asn_DEF_Union, "<INTEGER>1</INTEGER><INTEGER>2</INTEGER>", 0},
	{&asn_DEF_Union, "<INTEGER>1</INTEGER><INTEGER>2</INTEGER><INTEGER>3</INTEGER><INTEGER>4</INTEGER>", 0},
	{&asn_DEF_Union, "", 0},
	{&asn_DEF_Union, "<INTEGER>5</INTEGER>", 0},
	{&asn_DEF_ByName, "<INTEGER>5</INTEGER><INTEGER>6</INTEGER>", 1},
	{&asn_DEF_ByName, "<INTEGER>6</INTEGER><INTEGER>5</INTEGER>", 0},
	{&asn_DEF_ByName, "<INTEGER>5</INTEGER>", 0},
	{&asn_DEF_ByName, "<INTEGER>40</INTEGER><INTEGER>41</INTEGER>", 0},
	{&asn_DEF_Names, "<INTEGER>5</INTEGER><INTEGER>5</INTEGER>", 1},
	{&asn_DEF_Names, "<INTEGER>5</INTEGER>", 0},
	{&asn_DEF_Names, "<INTEGER>5</INTEGER><INTEGER>6</INTEGER>", 0},
	{&asn_DEF_Names, "<INTEGER>40</INTEGER><INTEGER>40</INTEGER>", 0},
	{&asn_DEF_Empty, "", 1},
	{&asn_DEF_Empty, "<INTEGER>0</INTEGER>", 0},
	{&asn_DEF_Empty, "<INTEGER>1</INTEGER>", 0},
	{&asn_DEF_Except, "", 1},
	{&asn_DEF_Except, "<INTEGER>2</INTEGER>", 1},
	{&asn_DEF_Except, "<INTEGER>1</INTEGER><INTEGER>1</INTEGER>", 1},
	{&asn_DEF_Except, "<INTEGER>1</INTEGER>", 0},
	{&asn_DEF_Minus, "<INTEGER>1</INTEGER>", 1},
	{&asn_DEF_Minus, "<INTEGER>3</INTEGER>", 1},
	{&asn_DEF_Minus, "<INTEGER>2</INTEGER>", 0},
	{&asn_DEF_Minus, "<INTEGER>4</INTEGER>", 0},
	{&asn_DEF_Minus, "", 0},
	{&asn_DEF_Twice, "<INTEGER>1</INTEGER>", 1},
	{&asn_DEF_Twice, "<INTEGER>2</INTEGER>", 1},
	{&asn_DEF_Twice, "<INTEGER>3</INTEGER>", 0},
	{&asn_DEF_Twice, "", 0},
	{&asn_DEF_Twice, "<INTEGER>1</INTEGER><INTEGER>2</INTEGER>", 0},
	{&asn_DEF_Inter, "<INTEGER>2</INTEGER>", 1},
	{&asn_DEF_Inter, "<INTEGER>1</INTEGER>", 0},
	{&asn_DEF_Inter, "<INTEGER>3</INTEGER>", 0},
	{&asn_DEF_Sized, "<INTEGER>1</INTEGER>", 1},
	{&asn_DEF_Sized, "<INTEGER>1</INTEGER><INTEGER>2</INTEGER><INTEGER>3</INTEGER>", 0},
	{&asn_DEF_Sized, "<INTEGER>2</INTEGER>", 0},
	{&asn_DEF_Sized, "", 0},
	{&asn_DEF_Sized, "<INTEGER>1</INTEGER><INTEGER>2</INTEGER>", 0},
	{&asn_DEF_SizeOr, "<INTEGER>1</INTEGER>", 1},
	{&asn_DEF_SizeOr, "<INTEGER>7</INTEGER><INTEGER>8</INTEGER><INTEGER>9</INTEGER>", 1},
	{&asn_DEF_SizeOr, "<INTEGER>1</INTEGER><INTEGER>1</INTEGER><INTEGER>1</INTEGER>", 1},
	{&asn_DEF_SizeOr, "<INTEGER>2</INTEGER>", 0},
	{&asn_DEF_SizeOr, "", 0},
	{&asn_DEF_SizeOr, "<INTEGER>1</INTEGER><INTEGER>2</INTEGER>", 0},
	{&asn_DEF_NotSize, "", 1},
	{&asn_DEF_NotSize, "<INTEGER>2</INTEGER><INTEGER>1</INTEGER>", 1},
	{&asn_DEF_NotSize, "<INTEGER>3</INTEGER><INTEGER>4</INTEGER><INTEGER>5</INTEGER>", 1},
	{&asn_DEF_NotSize, "<INTEGER>1</INTEGER><INTEGER>2</INTEGER>", 0},
	{&asn_DEF_NotSize, "<INTEGER>7</INTEGER>", 0},
	{&asn_DEF_SizeMinus, "<INTEGER>3</INTEGER><INTEGER>4</INTEGER>", 1},
	{&asn_DEF_SizeMinus, "<INTEGER>2</INTEGER><INTEGER>1</INTEGER>", 1},
	{&asn_DEF_SizeMinus, "<INTEGER>1</INTEGER><INTEGER>2</INTEGER><INTEGER>3</INTEGER>", 1},
	{&asn_DEF_SizeMinus, "<INTEGER>1</INTEGER><INTEGER>2</INTEGER>", 0},
	{&asn_DEF_SizeMinus, "<INTEGER>7</INTEGER>", 0},
	{&asn_DEF_SizeMinus, "", 0},
	{&asn_DEF_SizeMinus, "<INTEGER>1</INTEGER><INTEGER>2</INTEGER><INTEGER>3</INTEGER><INTEGER>4</INTEGER>", 0},
	{&asn_DEF_OctMinus, "02", 1},
	{&asn_DEF_OctMinus, "0101", 1},
	{&asn_DEF_OctMinus, "010203", 1},
	{&asn_DEF_OctMinus, "01", 0},
	{&asn_DEF_OctMinus, "", 0},
	{&asn_DEF_OctMinus, "01020304", 0},
	{&asn_DEF_Extended, "<INTEGER>1</INTEGER>", 1},
	{&asn_DEF_Extended, "<INTEGER>9</INTEGER>", 1},
	{&asn_DEF_Extended, "", 1},
	{&asn_DEF_ExtendedAdd, "<INTEGER>1</INTEGER>", 1},
	{&asn_DEF_ExtendedAdd, "<INTEGER>2</INTEGER>", 1},
	{&asn_DEF_ExtendedAdd, "<INTEGER>9</INTEGER>", 1},
	{&asn_DEF_Serial, "<INTEGER>2</INTEGER>", 1},
	{&asn_DEF_Serial, "<INTEGER>1</INTEGER>", 0},
	{&asn_DEF_Serial, "<INTEGER>3</INTEGER>", 0},
	{&asn_DEF_Serial, "", 0},
	{&asn_DEF_Sub, "<INTEGER>1</INTEGER><INTEGER>2</INTEGER><INTEGER>3</INTEGER>", 1},
	{&asn_DEF_Sub, "<INTEGER>4</INTEGER>", 1},
	{&asn_DEF_Sub, "<INTEGER>7</INTEGER>", 1},
	{&asn_DEF_Sub, "<INTEGER>8</INTEGER>", 0},
	{&asn_DEF_Sub, "<INTEGER>1</INTEGER>", 0},
	{&asn_DEF_Big, "<INTEGER>9223372036854775807</INTEGER><INTEGER>-1</INTEGER>", 1},
	{&asn_DEF_Big, "<INTEGER>9223372036854775806</INTEGER><INTEGER>-1</INTEGER>", 0},
	{&asn_DEF_Big, "<INTEGER>9223372036854775807</INTEGER><INTEGER>1</INTEGER>", 0},
	{&asn_DEF_Elements, "<Union><INTEGER>4</INTEGER></Union><Union><INTEGER>1</INTEGER><INTEGER>2</INTEGER><INTEGER>3</INTEGER></Union>", 1},
	{&asn_DEF_Elements, "", 1},
	{&asn_DEF_Elements, "<Union><INTEGER>4</INTEGER></Union><Union><INTEGER>1</INTEGER><INTEGER>2</INTEGER></Union>", 0},
	{&asn_DEF_Each, "<INTEGER>1</INTEGER><INTEGER>2</INTEGER><INTEGER>1</INTEGER>", 1},
	{&asn_DEF_Each, "", 1},
	{&asn_DEF_Each, "<INTEGER>3</INTEGER>", 0},
	{&asn_DEF_Each, "<INTEGER>1</INTEGER><INTEGER>3</INTEGER>", 0},
	{&asn_DEF_EachList, "<L><INTEGER>1</INTEGER></L><L><INTEGER>1</INTEGER></L>", 1},
	{&asn_DEF_EachList, "<L><INTEGER>1</INTEGER></L><L><INTEGER>2</INTEGER></L>", 0},
	{&asn_DEF_InnerOr, "<INTEGER>9</INTEGER>", 1},
	{&asn_DEF_InnerOr, "<INTEGER>1</INTEGER><INTEGER>1</INTEGER>", 1},
	{&asn_DEF_InnerOr, "", 1},
	{&asn_DEF_InnerOr, "<INTEGER>2</INTEGER>", 0},
	{&asn_DEF_InnerOr, "<INTEGER>9</INTEGER><INTEGER>9</INTEGER>", 0},
	{&asn_DEF_Bag, "<INTEGER>1</INTEGER><INTEGER>2</INTEGER><INTEGER>2</INTEGER>", 1},
	{&asn_DEF_Bag, "<INTEGER>2</INTEGER><INTEGER>1</INTEGER><INTEGER>2</INTEGER>", 1},
	{&asn_DEF_Bag, "<INTEGER>2</INTEGER><INTEGER>2</INTEGER><INTEGER>1</INTEGER>", 1},
	{&asn_DEF_Bag, "<INTEGER>7</INTEGER>", 1},
	{&asn_DEF_Bag, "<INTEGER>1</INTEGER><INTEGER>2</INTEGER>", 0},
	{&asn_DEF_Bag, "<INTEGER>1</INTEGER><INTEGER>1</INTEGER><INTEGER>2</INTEGER>", 0},
	{&asn_DEF_Bag, "<INTEGER>1</INTEGER><INTEGER>2</INTEGER><INTEGER>2</INTEGER><INTEGER>2</INTEGER>", 0},
	{&asn_DEF_Bag, "", 0},
	{&asn_DEF_Bag, "<INTEGER>8</INTEGER>", 0},
	{&asn_DEF_BagValue, "<Def><a>1</a></Def><Def><a>2</a><b><false/></b></Def><Def><a>1</a><b><false/></b></Def>", 1},
	{&asn_DEF_BagValue, "<Def><a>1</a><b><false/></b></Def><Def><a>1</a><b><true/></b></Def><Def><a>2</a><b><false/></b></Def>", 1},
	{&asn_DEF_BagValue, "<Def><a>2</a><b><false/></b></Def><Def><a>1</a><b><false/></b></Def><Def><a>1</a></Def>", 1},
	{&asn_DEF_BagValue, "<Def><a>1</a></Def><Def><a>2</a></Def><Def><a>1</a><b><false/></b></Def>", 0},
	{&asn_DEF_BagValue, "<Def><a>1</a></Def><Def><a>1</a></Def><Def><a>2</a><b><false/></b></Def><Def><a>1</a><b><false/></b></Def>", 0},
	{&asn_DEF_BagValue, "<Def><a>1</a></Def><Def><a>2</a><b><false/></b></Def>", 0},
	{&asn_DEF_BagBagValue, "<T><INTEGER>3</INTEGER></T><T><INTEGER>2</INTEGER><INTEGER>1</INTEGER></T>", 1},
	{&asn_DEF_BagBagValue, "<T><INTEGER>1</INTEGER><INTEGER>2</INTEGER></T><T><INTEGER>3</INTEGER></T>", 1},
	{&asn_DEF_BagBagValue, "<T><INTEGER>1</INTEGER><INTEGER>3</INTEGER></T><T><INTEGER>2</INTEGER></T>", 0},
	{&asn_DEF_BagBagValue, "<T><INTEGER>1</INTEGER><INTEGER>2</INTEGER></T><T><INTEGER>3</INTEGER></T><T></T>", 0},
	{&asn_DEF_DefLeft, "<a>1</a>", 1},
	{&asn_DEF_DefLeft, "<a>1</a><b><true/></b>", 1},
	{&asn_DEF_DefLeft, "<a>1</a><b><false/></b>", 0},
	{&asn_DEF_DefLeft, "<a>2</a>", 0},
	{&asn_DEF_DefGiven, "<a>1</a>", 1},
	{&asn_DEF_DefGiven, "<a>1</a><b><true/></b>", 1},
	{&asn_DEF_DefGiven, "<a>1</a><b><false/></b>", 0},
	{&asn_DEF_DefGiven, "<a>2</a>", 0},
	{&asn_DEF_DefOther, "<a>1</a><b><false/></b>", 1},
	{&asn_DEF_DefOther, "<a>2</a>", 1},
	{&asn_DEF_DefOther, "<a>2</a><b><true/></b>", 1},
	{&asn_DEF_DefOther, "<a>1</a>", 0},
	{&asn_DEF_DefOther, "<a>1</a><b><true/></b>", 0},
	{&asn_DEF_DefOther, "<a>2</a><b><false/></b>", 0},
	{&asn_DEF_OptNone, "<a>1</a>", 1},
	{&asn_DEF_OptNone, "<a>1</a><c></c>", 0},
	{&asn_DEF_OptNone, "<a>2</a>", 0},
	{&asn_DEF_OptEmpty, "<a>1</a><c></c>", 1},
	{&asn_DEF_OptEmpty, "<a>1</a>", 0},
	{&asn_DEF_OptEmpty, "<a>1</a><c><INTEGER>1</INTEGER></c>", 0},
	{&asn_DEF_DeepValue, "<c><x>1</x></c>", 1},
	{&asn_DEF_DeepValue, "<s><a>3</a></s><c><x>1</x></c>", 1},
	{&asn_DEF_DeepValue, "<s><a>3</a><b><true/></b></s><c><x>1</x></c>", 1},
	{&asn_DEF_DeepValue, "<s><a>4</a></s><c><y><a>1</a><b><false/></b></y></c>", 1},
	{&asn_DEF_DeepValue, "<s><a>3</a><b><false/></b></s><c><x>1</x></c>", 0},
	{&asn_DEF_DeepValue, "<c><z>1</z></c>", 0},
	{&asn_DEF_DeepValue, "<c><y><a>1</a><b><false/></b></y></c>", 0},
	{&asn_DEF_SeValue, "<a>1</a><c>q</c>", 1},
	{&asn_DEF_SeValue, "<a>1</a><b><true/></b><c>q</c>", 1},
	{&asn_DEF_SeValue, "<a>1</a>", 0},
	{&asn_DEF_SeValue, "<a>1</a><b><false/></b><c>q</c>", 0},
	{&asn_DEF_SeValue, "<a>1</a><c>Q</c>", 0},
	{&asn_DEF_GrownValue, "<a>1</a>", 1},
	{&asn_DEF_GrownValue, "<a>1</a><b>1</b>", 0},
	{&asn_DEF_GrownValue, "<a>2</a>", 0},
	{&asn_DEF_ChoValue, "<x>5</x>", 1},
	{&asn_DEF_ChoValue, "<y><a>1</a></y>", 1},
	{&asn_DEF_ChoValue, "<y><a>1</a><b><true/></b></y>", 1},
	{&asn_DEF_ChoValue, "<x>6</x>", 0},
	{&asn_DEF_ChoValue, "<z>5</z>", 0},
	{&asn_DEF_ChoValue, "<y><a>1</a><b><false/></b></y>", 0},
	{&asn_DEF_ChoNot, "<x>6</x>", 1},
	{&asn_DEF_ChoNot, "<z>5</z>", 1},
	{&asn_DEF_ChoNot, "<x>5</x>", 0},
	{&asn_DEF_RecValue, "<a>1</a>", 1},
	{&asn_DEF_RecValue, "<a>2</a><next><a>1</a></next>", 1},
	{&asn_DEF_RecValue, "<a>2</a>", 0},
	{&asn_DEF_RecValue, "<a>1</a><next><a>1</a></next>", 0},
	{&asn_DEF_RecValue, "<a>2</a><next><a>1</a><next><a>1</a></next></next>", 0},
	{&asn_DEF_Oct, "01", 1},
	{&asn_DEF_Oct, "02", 1},
	{&asn_DEF_Oct, "AB", 1},
	{&asn_DEF_Oct, "", 1},
	{&asn_DEF_Oct, "03", 0},
	{&asn_DEF_Oct, "0102", 0},
	{&asn_DEF_Oct, "00", 0},
	{&asn_DEF_OctNot, "", 1},
	{&asn_DEF_OctNot, "0101", 1},
	{&asn_DEF_OctNot, "02", 1},
	{&asn_DEF_OctNot, "01", 0},
	{&asn_DEF_OctSize, "01", 1},
	{&asn_DEF_OctSize, "0000", 1},
	{&asn_DEF_OctSize, "02", 0},
	{&asn_DEF_OctSize, "", 0},
	{&asn_DEF_OctSize, "000000", 0},
	{&asn_DEF_OctBits, "A0", 1},
	{&asn_DEF_OctBits, "0180", 1},
	{&asn_DEF_OctBits, "80", 0},
	{&asn_DEF_OctBits, "01", 0},
	{&asn_DEF_OctBits, "A000", 0},
	{&asn_DEF_OctBits, "", 0},
	{&asn_DEF_Bits, "101", 1},
	{&asn_DEF_Bits, "", 1},
	{&asn_DEF_Bits, "11110000", 1},
	{&asn_DEF_Bits, "1010", 0},
	{&asn_DEF_Bits, "10100000", 0},
	{&asn_DEF_Bits, "10", 0},
	{&asn_DEF_Bits, "1111", 0},
	{&asn_DEF_Bits, "111100000", 0},
	{&asn_DEF_NamedValue, "101", 1},
	{&asn_DEF_NamedValue, "1010000", 1},
	{&asn_DEF_NamedValue, "10100000", 1},
	{&asn_DEF_NamedValue, "01", 1},
	{&asn_DEF_NamedValue, "01000", 1},
	{&asn_DEF_NamedValue, "010", 1},
	{&asn_DEF_NamedValue, "", 0},
	{&asn_DEF_NamedValue, "1", 0},
	{&asn_DEF_NamedValue, "1001", 0},
	{&asn_DEF_NamedValue, "11", 0},
	{&asn_DEF_NamedNone, "", 1},
	{&asn_DEF_NamedNone, "0", 1},
	{&asn_DEF_NamedNone, "00000000", 1},
	{&asn_DEF_NamedNone, "1", 0},
	{&asn_DEF_NamedNone, "01", 0},
	{&asn_DEF_NamedSized, "10100000", 1},
	{&asn_DEF_NamedSized, "10000000", 0},
	{&asn_DEF_NamedSized, "11100000", 0},
	{&asn_DEF_NamedSized, "00000000", 0},
	{&asn_DEF_Oid, "1.2.3", 1},
	{&asn_DEF_Oid, "1.3.4294967000", 1},
	{&asn_DEF_Oid, "1.2.4", 0},
	{&asn_DEF_Oid, "1.2", 0},
	{&asn_DEF_Oid, "1.2.3.0", 0},
	{&asn_DEF_Oid, "1.3.4294967001", 0},
	{&asn_DEF_Roid, "1.2", 1},
	{&asn_DEF_Roid, "1.3", 0},
	{&asn_DEF_Roid, "1", 0},
	{&asn_DEF_Roid, "1.2.0", 0},
	{&asn_DEF_RealHalf, "<r>1.5</r>", 1},
	{&asn_DEF_RealHalf, "<r>1.5E0</r>", 1},
	{&asn_DEF_RealHalf, "<r>15E-1</r>", 1},
	{&asn_DEF_RealHalf, "<r>1.6</r>", 0},
	{&asn_DEF_RealHalf, "<r>-1.5</r>", 0},
	{&asn_DEF_RealHalf, "<r>0</r>", 0},
	{&asn_DEF_RealBase2, "<r>1.5</r>", 1},
	{&asn_DEF_RealBase2, "<r>3</r>", 0},
	{&asn_DEF_RealBase2, "<r>0.75</r>", 0},
	{&asn_DEF_RealZero, "<r>0</r>", 1},
	{&asn_DEF_RealZero, "<r>-0</r>", 0},
	{&asn_DEF_RealZero, "<r>1</r>", 0},
	{&asn_DEF_RealMinusZero, "<r>-0</r>", 1},
	{&asn_DEF_RealMinusZero, "<r>0</r>", 0},
	{&asn_DEF_RealMinusZero, "<r>-1</r>", 0},
	{&asn_DEF_RealSpecial, "<r><PLUS-INFINITY/></r>", 1},
	{&asn_DEF_RealSpecial, "<r><NOT-A-NUMBER/></r>", 1},
	{&asn_DEF_RealSpecial, "<r><MINUS-INFINITY/></r>", 0},
	{&asn_DEF_RealSpecial, "<r>0</r>", 0},
	{&asn_DEF_Text, "<s>a&lt;b&amp;c&gt;d \"e\"\? </s>", 1},
	{&asn_DEF_Text, "<s></s>", 1},
	{&asn_DEF_Text, "<s>a&lt;b&amp;c&gt;d \"e\"\?</s>", 0},
	{&asn_DEF_Text, "<s>a</s>", 0},
	{&asn_DEF_Tuple, "<s>a</s>", 1},
	{&asn_DEF_Wide, "<u>A&lt;</u><m>&amp;B</m>", 1},
	{&asn_DEF_Wide, "<u>A&gt;</u><m>&amp;B</m>", 0},
	{&asn_DEF_Wide, "<u>A&lt;</u><m>&amp;b</m>", 0},
	{&asn_DEF_Times, "<g>20260101120000Z</g><t>260101120000Z</t><d>2026-01-01</d>", 1},
	{&asn_DEF_Times, "<g>20260101120001Z</g><t>260101120000Z</t><d>2026-01-01</d>", 0},
	{&asn_DEF_Times, "<g>20260101120000Z</g><t>260101120001Z</t><d>2026-01-01</d>", 0},
	{&asn_DEF_Times, "<g>20260101120000Z</g><t>260101120000Z</t><d>2026-01-02</d>", 0},
	{&asn_DEF_Rest, "<e><e1/></e><o>00FF</o><h>1</h><i>2.999.1</i><z></z>", 1},
	{&asn_DEF_Rest, "<e><e1/></e><o>00FF</o><h>1000</h><i>2.999.1</i><z></z>", 1},
	{&asn_DEF_Rest, "<e><e0/></e><o>00FF</o><h>1</h><i>2.999.1</i><z></z>", 0},
	{&asn_DEF_Rest, "<e><e1/></e><o>00FE</o><h>1</h><i>2.999.1</i><z></z>", 0},
	{&asn_DEF_Rest, "<e><e1/></e><o>00FF</o><h></h><i>2.999.1</i><z></z>", 0},
	{&asn_DEF_Rest, "<e><e1/></e><o>00FF</o><h>11</h><i>2.999.1</i><z></z>", 0},
	{&asn_DEF_Rest, "<e><e1/></e><o>00FF</o><h>1</h><i>2.999.2</i><z></z>", 0},
	{&asn_DEF_Rest, "<e><e1/></e><o>00FF</o><h>1</h><i>2.999.1</i>", 0},
	{&asn_DEF_Holder, "", 1},
	{&asn_DEF_Holder, "<l><INTEGER>1</INTEGER></l><d><a>1</a></d><c><x>1</x></c><o>1.2.3</o><q><L><INTEGER>1</INTEGER></L><L><INTEGER>1</INTEGER></L></q><k><INTEGER>5</INTEGER><INTEGER>6</INTEGER></k>", 1},
	{&asn_DEF_Holder, "<l><INTEGER>2</INTEGER></l>", 0},
	{&asn_DEF_Holder, "<d><a>2</a></d>", 0},
	{&asn_DEF_Holder, "<c><x>2</x></c>", 0},
	{&asn_DEF_Holder, "<o>1.2.4</o>", 0},
	{&asn_DEF_Holder, "<q><L><INTEGER>1</INTEGER></L><L><INTEGER>2</INTEGER></L></q>", 0},
	{&asn_DEF_Holder, "<k><INTEGER>6</INTEGER></k>", 0},
	{&asn_DEF_Inner, "<l><INTEGER>1</INTEGER></l>", 1},
	{&asn_DEF_Inner, "", 1},
	{&asn_DEF_Inner, "<l><INTEGER>2</INTEGER></l>", 0},
	{&asn_DEF_InnerValues, "<d><a>1</a></d><c><z>2</z></c><o>05</o><l><INTEGER>2</INTEGER></l>", 1},
	{&asn_DEF_InnerValues, "<d><a>1</a><b><true/></b></d><c><z>2</z></c><o>05</o><l><INTEGER>2</INTEGER></l>", 1},
	{&asn_DEF_InnerValues, "<d><a>1</a><b><false/></b></d><c><z>2</z></c><o>05</o><l><INTEGER>2</INTEGER></l>", 0},
	{&asn_DEF_InnerValues, "<d><a>1</a></d><c><z>3</z></c><o>05</o><l><INTEGER>2</INTEGER></l>", 0},
	{&asn_DEF_InnerValues, "<d><a>1</a></d><c><x>2</x></c><o>05</o><l><INTEGER>2</INTEGER></l>", 0},
	{&asn_DEF_InnerValues, "<d><a>1</a></d><c><z>2</z></c><o>06</o><l><INTEGER>2</INTEGER></l>", 0},
	{&asn_DEF_InnerValues, "<d><a>1</a></d><c><z>2</z></c><o>05</o><l><INTEGER>3</INTEGER></l>", 0},
	{&asn_DEF_InnerUnion, "<a>9</a><b><true/></b>", 1},
	{&asn_DEF_InnerUnion, "<a>9</a>", 1},
	{&asn_DEF_InnerUnion, "<a>9</a><b><false/></b>", 0},
	{&asn_DEF_InnerUnion, "<a>1</a><b><true/></b>", 1},
	{&asn_DEF_InnerUnion, "<a>1</a>", 1},
	{&asn_DEF_InnerUnion, "<a>1</a><b><false/></b>", 0},
	{&asn_DEF_OfClass, "<v><INTEGER>8</INTEGER></v><id>1</id>", 1},
	{&asn_DEF_OfClass, "<v><INTEGER>9</INTEGER></v><id>1</id>", 0},
	{&asn_DEF_Imported, "<INTEGER>40</INTEGER><INTEGER>41</INTEGER>", 1},
	{&asn_DEF_Imported, "<INTEGER>5</INTEGER><INTEGER>6</INTEGER>", 0},
	{&asn_DEF_Imported, "<INTEGER>40</INTEGER>", 0},
	{&asn_DEF_ImportedValue, "<INTEGER>40</INTEGER><INTEGER>41</INTEGER>", 1},
	{&asn_DEF_ImportedValue, "<INTEGER>5</INTEGER><INTEGER>6</INTEGER>", 0},
	{&asn_DEF_Parameterized, "<INTEGER>5</INTEGER><INTEGER>6</INTEGER>", 1},
	{&asn_DEF_Parameterized, "<INTEGER>40</INTEGER><INTEGER>41</INTEGER>", 1},
	{&asn_DEF_Parameterized, "<INTEGER>40</INTEGER>", 1},
	{&asn_DEF_Parameterized, "<INTEGER>5</INTEGER>", 0},
	{&asn_DEF_Parameterized, "<INTEGER>6</INTEGER><INTEGER>5</INTEGER>", 0},
	{&asn_DEF_Parameterized, "<INTEGER>41</INTEGER>", 0},
};
/* cases end */

static const enum asn_transfer_syntax syntaxes[] = {
	ATS_DER, ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER,
	ATS_BASIC_OER, ATS_BASIC_XER, ATS_JER};

/* The check of one structure; returns 1 if the value is not as expected */
static int
check(const struct test *t, const void *st, const char *how) {
	char err[256];
	size_t errlen = sizeof(err);
	int valid = !asn_check_constraints(t->td, st, err, &errlen);
	if(valid == t->valid) return 0;
	fprintf(stderr, "%s %s (%s): %s, expected %s\n", t->td->name, t->value,
		how, valid ? "accepted" : err, t->valid ? "valid" : "invalid");
	return 1;
}

static int
valid(const asn_TYPE_descriptor_t *td, const void *st) {
	return !asn_check_constraints(td, st, 0, 0);
}

/* Structures which no decoder makes */
static void
by_hand(void) {
	static uint8_t dirty[] = {0xbf};	/* 101, unused bits set */
	static uint8_t zeros[] = {0xa0, 0x00};	/* {p, r}, trailing 0 bits */
	/* a 1 and an extension addition which is not known */
	static const uint8_t grown[] = {0x30, 0x06, 0x80, 0x01, 0x01,
		0x85, 0x01, 0x07};
	Bits_t bits;
	NamedValue_t named;
	ChoValue_t cho;
	GrownValue_t *gr = 0;
	asn_dec_rval_t rv;

	memset(&bits, 0, sizeof(bits));
	bits.buf = dirty;
	bits.size = 1;
	bits.bits_unused = 5;
	assert(valid(&asn_DEF_Bits, &bits));

	memset(&named, 0, sizeof(named));
	named.buf = zeros;
	named.size = 2;
	assert(valid(&asn_DEF_NamedValue, &named));

	/* no alternative: the CHOICE is not valid, whatever the value set */
	memset(&cho, 0, sizeof(cho));
	assert(!valid(&asn_DEF_ChoValue, &cho));

	/* the root is the single value; the addition is not kept */
	rv = ber_decode(0, &asn_DEF_GrownValue, (void **)&gr, grown,
			sizeof(grown));
	assert(rv.code == RC_OK);
	assert(valid(&asn_DEF_GrownValue, gr));
	ASN_STRUCT_FREE(asn_DEF_GrownValue, gr);
}

/* Random filling takes one of the values where they are listed */
static void
random_values(void) {
	static const asn_TYPE_descriptor_t *const listed[] = {&asn_DEF_Union,
		&asn_DEF_Extended, &asn_DEF_OctBits};
	size_t k;
	int i;
	for(k = 0; k < sizeof(listed) / sizeof(listed[0]); k++) {
		for(i = 0; i < 100; i++) {
			void *st = 0;
			assert(asn_random_fill(listed[k], &st, 100) == 0);
			assert(valid(listed[k], st));
			ASN_STRUCT_FREE(*listed[k], st);
		}
	}
}

int
main(void) {
	size_t i, k;
	int bad = 0;

	for(i = 0; i < sizeof(tests) / sizeof(tests[0]); i++) {
		const struct test *t = &tests[i];
		char xml[1024];
		void *st = 0;
		asn_dec_rval_t rv;

		snprintf(xml, sizeof(xml), "<%s>%s</%s>", t->td->xml_tag,
			 t->value, t->td->xml_tag);
		rv = asn_decode(0, ATS_BASIC_XER, t->td, &st, xml, strlen(xml));
		if(rv.code != RC_OK) {
			fprintf(stderr, "%s: cannot read %s\n", t->td->name, xml);
			bad++;
			ASN_STRUCT_FREE(*t->td, st);
			continue;
		}
		bad += check(t, st, "XER");
		for(k = 0; k < sizeof(syntaxes) / sizeof(syntaxes[0]); k++) {
			asn_encode_to_new_buffer_result_t enc;
			void *copy = 0;
			char how[16];

			snprintf(how, sizeof(how), "syntax %d", (int)syntaxes[k]);
			enc = asn_encode_to_new_buffer(0, syntaxes[k], t->td, st);
			if(enc.result.encoded < 0) {
				/* a value outside a visible SIZE need not encode */
				if(t->valid) {
					fprintf(stderr, "%s %s: not encoded in %s\n",
						t->td->name, t->value, how);
					bad++;
				}
				free(enc.buffer);
				continue;
			}
			rv = asn_decode(0, syntaxes[k], t->td, &copy, enc.buffer,
					(size_t)enc.result.encoded);
			if(rv.code != RC_OK) {
				fprintf(stderr, "%s %s: not decoded from %s\n",
					t->td->name, t->value, how);
				bad++;
			} else {
				bad += check(t, copy, how);
			}
			free(enc.buffer);
			ASN_STRUCT_FREE(*t->td, copy);
		}
		ASN_STRUCT_FREE(*t->td, st);
	}
	by_hand();
	random_values();
	printf("%zu values, %d wrong\n", sizeof(tests) / sizeof(tests[0]), bad);
	assert(bad == 0);
	return 0;
}
