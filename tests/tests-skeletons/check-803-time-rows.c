/*
 * The row of X.691 Table 2 that the settings of a TIME subtype select (X.691
 * 32.1.2, 32.1.3, 32.11.1) and the form of X.696 29.1: asn_time_rows_select()
 */
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <asn_time_parse.h>

struct one {
	const char *set[2];	/* the boxes of the union */
	int count;
	int row, drow, trow, n;
};

static const struct one table[] = {
	{ { "Basic=Date Date=C Year=Basic" }, 1, 1, 1, 0, 0 },
	{ { "Basic=Date Date=C Year=Negative" }, 1, 2, 2, 0, 0 },
	{ { "Basic=Date Date=Y Year=Basic" }, 1, 3, 3, 0, 0 },
	{ { "Basic=Date Date=Y Year=Negative" }, 1, 4, 4, 0, 0 },
	{ { "Basic=Date Date=YM Year=Basic" }, 1, 5, 5, 0, 0 },
	{ { "Basic=Date Date=YM Year=Negative" }, 1, 6, 6, 0, 0 },
	{ { "Basic=Date Date=YMD Year=Basic" }, 1, 7, 7, 0, 0 },
	{ { "Basic=Date Date=YMD Year=Negative" }, 1, 8, 8, 0, 0 },
	{ { "Basic=Date Date=YD Year=Basic" }, 1, 9, 9, 0, 0 },
	{ { "Basic=Date Date=YD Year=Negative" }, 1, 10, 10, 0, 0 },
	{ { "Basic=Date Date=YW Year=Basic" }, 1, 11, 11, 0, 0 },
	{ { "Basic=Date Date=YW Year=Negative" }, 1, 12, 12, 0, 0 },
	{ { "Basic=Date Date=YWD Year=Basic" }, 1, 13, 13, 0, 0 },
	{ { "Basic=Date Date=YWD Year=Negative" }, 1, 14, 14, 0, 0 },
	{ { "Basic=Time Time=H Local-or-UTC=L" }, 1, 15, 0, 15, 0 },
	{ { "Basic=Time Time=H Local-or-UTC=Z" }, 1, 16, 0, 16, 0 },
	{ { "Basic=Time Time=H Local-or-UTC=LD" }, 1, 17, 0, 17, 0 },
	{ { "Basic=Time Time=HM Local-or-UTC=L" }, 1, 18, 0, 18, 0 },
	{ { "Basic=Time Time=HM Local-or-UTC=Z" }, 1, 19, 0, 19, 0 },
	{ { "Basic=Time Time=HM Local-or-UTC=LD" }, 1, 20, 0, 20, 0 },
	{ { "Basic=Time Time=HMS Local-or-UTC=L" }, 1, 21, 0, 21, 0 },
	{ { "Basic=Time Time=HMS Local-or-UTC=Z" }, 1, 22, 0, 22, 0 },
	{ { "Basic=Time Time=HMS Local-or-UTC=LD" }, 1, 23, 0, 23, 0 },
	{ { "Basic=Time Time=HF3 Local-or-UTC=L" }, 1, 24, 0, 24, 3 },
	{ { "Basic=Time Time=HF1 Local-or-UTC=Z" }, 1, 25, 0, 25, 1 },
	{ { "Basic=Time Time=HF2 Local-or-UTC=LD" }, 1, 26, 0, 26, 2 },
	{ { "Basic=Time Time=HMF3 Local-or-UTC=L" }, 1, 27, 0, 27, 3 },
	{ { "Basic=Time Time=HMF4 Local-or-UTC=Z" }, 1, 28, 0, 28, 4 },
	{ { "Basic=Time Time=HMF5 Local-or-UTC=LD" }, 1, 29, 0, 29, 5 },
	{ { "Basic=Time Time=HMSF3 Local-or-UTC=L" }, 1, 30, 0, 30, 3 },
	{ { "Basic=Time Time=HMSF3 Local-or-UTC=Z" }, 1, 31, 0, 31, 3 },
	{ { "Basic=Time Time=HMSF3 Local-or-UTC=LD" }, 1, 32, 0, 32, 3 },
	{ { "Basic=Time Time=HMSF4 Local-or-UTC=L" }, 1, 30, 0, 30, 4 },
	{ { "Basic=Time Time=HMSF8 Local-or-UTC=L" }, 1, 30, 0, 30, 8 },
	{ { "Basic=Date-Time Date=YMD Year=Basic Time=HMS Local-or-UTC=L" }, 1, 33, 7, 21, 0 },
	{ { "Basic=Date-Time Date=YMD Year=Negative Time=HMS Local-or-UTC=LD" }, 1, 33, 8, 23, 0 },
	{ { "Basic=Date-Time Date=YMD Year=Basic Time=HMSF3 Local-or-UTC=L" }, 1, 33, 7, 30, 3 },
	{ { "Basic=Date-Time Date=YWD Year=Basic Time=H Local-or-UTC=Z" }, 1, 33, 13, 16, 0 },
	{ { "Basic=Date-Time Date=YD Year=Negative Time=HM Local-or-UTC=L" }, 1, 33, 10, 18, 0 },
	{ { "Basic=Interval Interval-type=SE SE-point=Date Date=YMD Year=Basic" }, 1, 34, 7, 0, 0 },
	{ { "Basic=Interval Interval-type=SE SE-point=Time Time=HMS Local-or-UTC=L" }, 1, 35, 0, 21, 0 },
	{ { "Basic=Interval Interval-type=SE SE-point=Date-Time Date=YMD Year=Negative Time=HMS Local-or-UTC=LD" }, 1, 36, 8, 23, 0 },
	{ { "Basic=Interval Interval-type=D" }, 1, 37, 0, 0, 0 },
	{ { "Basic=Interval Interval-type=SD SE-point=Date Date=YMD Year=Basic" }, 1, 38, 7, 0, 0 },
	{ { "Basic=Interval Interval-type=SD SE-point=Time Time=HMS Local-or-UTC=L" }, 1, 39, 0, 21, 0 },
	{ { "Basic=Interval Interval-type=SD SE-point=Date-Time Date=YMD Year=Basic Time=HMS Local-or-UTC=L" }, 1, 40, 7, 21, 0 },
	{ { "Basic=Interval Interval-type=DE SE-point=Date Date=YMD Year=Basic" }, 1, 41, 7, 0, 0 },
	{ { "Basic=Interval Interval-type=DE SE-point=Time Time=HMS Local-or-UTC=L" }, 1, 42, 0, 21, 0 },
	{ { "Basic=Interval Interval-type=DE SE-point=Date-Time Date=YMD Year=Basic Time=HMS Local-or-UTC=L" }, 1, 43, 7, 21, 0 },
	{ { "Basic=Rec-Interval Interval-type=SE SE-point=Date Date=YMD Year=Basic" }, 1, 44, 7, 0, 0 },
	{ { "Basic=Rec-Interval Interval-type=SE SE-point=Time Time=HMS Local-or-UTC=L" }, 1, 45, 0, 21, 0 },
	{ { "Basic=Rec-Interval Interval-type=SE SE-point=Date-Time Date=YMD Year=Negative Time=HMS Local-or-UTC=LD" }, 1, 46, 8, 23, 0 },
	{ { "Basic=Rec-Interval Interval-type=D" }, 1, 47, 0, 0, 0 },
	{ { "Basic=Rec-Interval Interval-type=SD SE-point=Date Date=YMD Year=Basic" }, 1, 48, 7, 0, 0 },
	{ { "Basic=Rec-Interval Interval-type=SD SE-point=Time Time=HMS Local-or-UTC=L" }, 1, 49, 0, 21, 0 },
	{ { "Basic=Rec-Interval Interval-type=SD SE-point=Date-Time Date=YMD Year=Basic Time=HMS Local-or-UTC=L" }, 1, 50, 7, 21, 0 },
	{ { "Basic=Rec-Interval Interval-type=DE SE-point=Date Date=YMD Year=Basic" }, 1, 51, 7, 0, 0 },
	{ { "Basic=Rec-Interval Interval-type=DE SE-point=Time Time=HMS Local-or-UTC=L" }, 1, 52, 0, 21, 0 },
	{ { "Basic=Rec-Interval Interval-type=DE SE-point=Date-Time Date=YMD Year=Basic Time=HMS Local-or-UTC=L" }, 1, 53, 7, 21, 0 },
	{ { "Basic=Interval Interval-type=SE SE-point=Time Time=HMSF3 Local-or-UTC=L" }, 1, 35, 0, 30, 3 },
	{ { "Basic=Rec-Interval Interval-type=SD SE-point=Date-Time Date=YMD Year=Basic Time=HF2 Local-or-UTC=Z" }, 1, 50, 7, 25, 2 },
	{ { "Basic=Date Date=YMD Year=Basic", "Basic=Date Date=YMD Year=Proleptic" }, 2, 7, 7, 0, 0 },
	{ { "Basic=Date Date=YMD Year=Basic", "Basic=Date Date=YMD Year=Negative" }, 2, 0, 0, 0, 0 },
	{ { "Basic=Date Date=YMD", 0 }, 1, 0, 0, 0, 0 },
	{ { "Basic=Date", 0 }, 1, 0, 0, 0, 0 },
	{ { "Basic=Date Date=YMD Year=Basic", "Basic=Date Date=YM Year=Basic" }, 2, 0, 0, 0, 0 },
	{ { "Basic=Time Time=HMSF3 Local-or-UTC=L", "Basic=Time Time=HMSF4 Local-or-UTC=L" }, 2, 0, 0, 0, 0 },
	{ { "Basic=Time Time=HMSF3 Local-or-UTC=L", "Basic=Time Time=HMSF3 Local-or-UTC=Z" }, 2, 0, 0, 0, 0 },
	{ { "Basic=Time Time=HMS Local-or-UTC=L Midnight=Start", "Basic=Time Time=HMS Local-or-UTC=L Midnight=End" }, 2, 21, 0, 21, 0 },
	{ { "Basic=Date-Time Date=YMD Year=Basic Time=HMS Local-or-UTC=L", "Basic=Date-Time Date=YMD Year=Negative Time=HMS Local-or-UTC=L" }, 2, 0, 0, 0, 0 },
	{ { "Basic=Date-Time Date=YM Year=Basic Time=HMS Local-or-UTC=L", 0 }, 1, 0, 0, 0, 0 },
	{ { "Basic=Interval Interval-type=SE SE-point=Date Date=YMD Year=Basic", 0 }, 1, 34, 7, 0, 0 },
	{ { "Basic=Interval Interval-type=SE Date=YMD Year=Basic", 0 }, 1, 0, 0, 0, 0 },
	{ { "Basic=Interval Interval-type=D", "Basic=Rec-Interval Interval-type=D" }, 2, 0, 0, 0, 0 },
	{ { "Basic=Rec-Interval Interval-type=D Recurrence=Unlimited", "Basic=Rec-Interval Interval-type=D Recurrence=R5" }, 2, 47, 0, 0, 0 },
};

int
main(void) {
	size_t i;
	int rowhit[54];
	memset(rowhit, 0, sizeof(rowhit));
	for(i = 0; i < sizeof(table) / sizeof(table[0]); i++) {
		const struct one *t = &table[i];
		asn_time_settings_t boxes[2];
		asn_time_rowsel_t sel;
		int j;
		for(j = 0; j < t->count; j++) {
			const char *why = 0;
			if(asn_time_settings_parse(t->set[j], strlen(t->set[j]), &boxes[j], &why)) {
				fprintf(stderr, "\"%s\": %s\n", t->set[j], why ? why : "?");
				abort();
			}
		}
		asn_time_rows_select(boxes, (size_t)t->count, &sel);
		if(sel.per_row != t->row || sel.per_drow != t->drow || sel.per_trow != t->trow || (t->n && sel.per_n != (size_t)t->n)) {
			fprintf(stderr, "\"%s\": row %d (%d, %d) n %lu, expected row %d (%d, %d)\n", t->set[0], sel.per_row, sel.per_drow, sel.per_trow, (unsigned long)sel.per_n, t->row, t->drow, t->trow);
			abort();
		}
		if(t->row && t->count == 1) rowhit[t->row] = 1;
	}
	for(i = 1; i <= 53; i++) assert(rowhit[i]);
	/* the forms of X.696 29.1 */
	{
		const struct { const char *set; int form, date, time, local; } oer[] = {
			{ "Basic=Date Date=Y Year=Basic", ASN_OERF_DATE, ASN_TIMED_Y, 0, 0 },
			{ "Basic=Date Date=YM Year=Negative", ASN_OERF_DATE, ASN_TIMED_YM, 0, 0 },
			{ "Basic=Date Date=YMD Year=L5", ASN_OERF_DATE, ASN_TIMED_YMD, 0, 0 },
			{ "Basic=Date Date=C Year=Basic", ASN_OERF_STRING, 0, 0, 0 },
			{ "Basic=Date Date=YD Year=Basic", ASN_OERF_STRING, 0, 0, 0 },
			{ "Basic=Time Time=H Local-or-UTC=L", ASN_OERF_TIME, 0, 1, ASN_TIMEL_L },
			{ "Basic=Time Time=HM Local-or-UTC=LD", ASN_OERF_TIME, 0, 2, ASN_TIMEL_LD },
			{ "Basic=Time Time=HMSF3 Local-or-UTC=Z", ASN_OERF_TIME, 0, 4, ASN_TIMEL_Z },
			{ "Basic=Time Time=HF3 Local-or-UTC=Z", ASN_OERF_STRING, 0, 0, 0 },
			{ "Basic=Time Time=HMF3 Local-or-UTC=Z", ASN_OERF_STRING, 0, 0, 0 },
			{ "Basic=Date-Time Date=YMD Year=Basic Time=HMS Local-or-UTC=LD", ASN_OERF_DATE_TIME, ASN_TIMED_YMD, 3, ASN_TIMEL_LD },
			{ "Basic=Date-Time Date=YD Year=Basic Time=HMS Local-or-UTC=L", ASN_OERF_STRING, 0, 0, 0 },
			{ "Basic=Interval Interval-type=D", ASN_OERF_DURATION, 0, 0, 0 },
			{ "Basic=Rec-Interval Interval-type=D", ASN_OERF_STRING, 0, 0, 0 },
			{ "Basic=Interval Interval-type=SE SE-point=Date Date=YMD Year=Basic", ASN_OERF_STRING, 0, 0, 0 },
		};
		for(i = 0; i < sizeof(oer) / sizeof(oer[0]); i++) {
			asn_time_settings_t b;
			asn_time_rowsel_t sel;
			{ const char *why = 0; assert(!asn_time_settings_parse(oer[i].set, strlen(oer[i].set), &b, &why)); }
			asn_time_rows_select(&b, 1, &sel);
			if(sel.oer_form != oer[i].form || (oer[i].form && oer[i].form != ASN_OERF_DURATION && (sel.oer_date != oer[i].date || sel.oer_time != oer[i].time || sel.oer_local != oer[i].local))) {
				fprintf(stderr, "\"%s\": form %d\n", oer[i].set, sel.oer_form);
				abort();
			}
		}
	}
	printf("PASS\n");
	return 0;
}
