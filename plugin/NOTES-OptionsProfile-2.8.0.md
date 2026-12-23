# lsOptionsProfile 2.8.0 - the dealer gamma line (2026-12-22)

Request: 22:28 CT "how can i use this ?  how can it be indicated?  what do you recommend and can yhou mock it up"; 22:32 "yes" to the mockup.
A third line under "Options" in a down wave only (ES / NQ, 8:30 AM - 3:00 PM): "Dealers sell drops ?" red = the ES (NQ) options' own net GEX is -20% or lower of all their GEX (it stays to -17%);
"Dealers: no help" white otherwise. A filter for the short at CR, not an entry. Row PZG in the dealer file (lra.mq_prism.gamma_side, the same sum as the tables the test used), at most 30 minutes old.
Measured: held 71 of 92 (77%, 59% normal) v 45 of 89 (51%, 58%), 49 days, ES and NQ, both halves. Not tested: live, in R, on SPX / NDX gamma (another scale). Up waves: not proven, no line.
The log LRA-OptReadMQ-*.csv has the line and the value at the end of each row. Everything else as 2.7.0 (NOTES-OptionsProfile-2.7.0.md).
