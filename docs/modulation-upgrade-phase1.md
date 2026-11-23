# Modulation upgrade phase1: spread labels

Base845edaac312aff0d3039c58002da37b3f275ef7e. Hardware destination17 remains
SPRD (parameter115); destination29 now displays V-SPRD (parameter95), matching
the browser. Only mod_dst_name's GRAIN display mapping changes. Numeric IDs,
canonical enum tokens, ranges, scalar/bulk protocols and audio remain untouched.
The existing long-label wrapping fits V-SPRD in the narrow matrix cards.

Strict destination/UI test:1,735,962 checks passed, including all four matrix
slots switching17→29, dirty signatures and label widths. Browser actual-label
function/table parity test passes for both names. Existing numeric/navigation
and mathematical tests remain intact. No bitmap or runtime state allocation.
