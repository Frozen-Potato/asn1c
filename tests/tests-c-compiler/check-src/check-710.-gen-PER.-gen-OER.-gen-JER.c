#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include <PersonnelRecord.h>

/*
 * The value of X.697 B.2, and its JER encoding in B.3. The Annex writes the
 * member name of the second child without quotes: it is the JSON string
 * "name" (decided with the Annex typos list).
 */
static const char b3[] =
    "       {\n"
    "              \"name\" : [ \"John\", \"P\", \"Smith\" ],\n"
    "              \"title\" : \"Director\",\n"
    "              \"number\" : 51,\n"
    "              \"date of hire\" : \"19710917\",\n"
    "              \"name of spouse\" : [ \"Mary\", \"T\", \"Smith\" ],\n"
    "              \"category\" : \"#\",\n"
    "              \"children\" : [\n"
    "                   {\n"
    "                         \"name\" : [ \"Ralph\", \"T\", \"Smith\" ],\n"
    "                         \"date of birth\": \"19571111\"\n"
    "                   },\n"
    "                   {\n"
    "                         \"name\" : [ \"Susan\", \"B\", \"Jones\" ],\n"
    "                         \"date of birth\" : \"19590717\"\n"
    "                   }\n"
    "              ],\n"
    "              \"assigned vehicle\" : [ \"FIAT\", \"500\" ],\n"
    "              \"certificate\" : \"AQIDBAX/7oiqzA==\"\n"
    "       }\n";

static const char b3_minified[] =
    "{\"name\":[\"John\",\"P\",\"Smith\"],\"title\":\"Director\",\"number\":51,"
    "\"date of hire\":\"19710917\",\"name of spouse\":[\"Mary\",\"T\",\"Smith\"],"
    "\"category\":\"#\",\"children\":[{\"name\":[\"Ralph\",\"T\",\"Smith\"],"
    "\"date of birth\":\"19571111\"},{\"name\":[\"Susan\",\"B\",\"Jones\"],"
    "\"date of birth\":\"19590717\"}],\"assigned vehicle\":[\"FIAT\",\"500\"],"
    "\"certificate\":\"AQIDBAX/7oiqzA==\"}";

static void
check_text(const OCTET_STRING_t *s, const char *text) {
    assert(s->size == strlen(text));
    assert(!memcmp(s->buf, text, s->size));
}

int
main(void) {
    PersonnelRecord_t *rec = NULL;
    char output[1024];
    asn_dec_rval_t d;
    asn_enc_rval_t e;
    static const uint8_t certificate[] = {1, 2, 3, 4, 5, 255, 238, 136, 170, 204};

    d = asn_decode(NULL, ATS_JER, &asn_DEF_PersonnelRecord, (void **)&rec, b3, strlen(b3));
    assert(d.code == RC_OK && d.consumed == strlen(b3));

    /* The value of B.2 */
    check_text(&rec->name.givenName, "John");
    check_text(&rec->name.initial, "P");
    check_text(&rec->name.familyName, "Smith");
    check_text(&rec->title, "Director");
    assert(rec->number == 51);
    check_text(&rec->dateOfHire, "19710917");
    check_text(&rec->nameOfSpouse.givenName, "Mary");
    assert(rec->category == category_employee);
    assert(rec->children && rec->children->list.count == 2);
    check_text(&rec->children->list.array[0]->name.givenName, "Ralph");
    check_text(&rec->children->list.array[0]->dateOfBirth, "19571111");
    check_text(&rec->children->list.array[1]->name.familyName, "Jones");
    assert(rec->assignedVehicle.present == Vehicle_PR_car);
    check_text(&rec->assignedVehicle.choice.car.make, "FIAT");
    check_text(&rec->assignedVehicle.choice.car.model, "500");
    assert(rec->certificate.size == sizeof(certificate));
    assert(!memcmp(rec->certificate.buf, certificate, sizeof(certificate)));
    puts("PASS: X.697 B.3 decodes to the record of B.2");

    e = asn_encode_to_buffer(NULL, ATS_JER_MINIFIED, &asn_DEF_PersonnelRecord, rec,
                             output, sizeof(output));
    assert(e.encoded == (ssize_t)strlen(b3_minified));
    assert(!memcmp(output, b3_minified, (size_t)e.encoded));
    puts("PASS: X.697 B.3 is the JER encoding of the record of B.2");

    ASN_STRUCT_FREE(asn_DEF_PersonnelRecord, rec);
    rec = NULL;
    d = asn_decode(NULL, ATS_JER, &asn_DEF_PersonnelRecord, (void **)&rec, b3_minified,
                   strlen(b3_minified));
    assert(d.code == RC_OK);
    ASN_STRUCT_FREE(asn_DEF_PersonnelRecord, rec);
    puts("PASS: X.697 B.3 round trip");
    return 0;
}
