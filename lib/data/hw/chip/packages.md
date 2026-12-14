# Package evidence

Page numbers refer to the PDF pages of the phone diagrams and parts lists. VS3 refers to Panasonic VS3_SER.PDF.
The package identifies the physical outline or family. When only dimensions are known, SMD sizes are length by width.
BGA259 and LGA54 are inferred from PCB footprints. A PCB land may be unpopulated. Grid dimensions and grouped terminals alone do not prove the fitted ball count.
A matching pin assignment identifies a compatible outline without establishing the exact ordering code.

## Dimensions inferred from placement drawings

The placement outline can include clearance. These estimates describe the drawings and cannot establish the exact body tolerance, package height or substrate technology.

- On C81 pp. 29/31 the 11 intervals of D1250 span 277 image units at 0.8 mm pitch. This gives 31.5 units/mm. D5400 spans 316 units, and 18 intervals span 284 units. The resulting 10 × 10 mm body and 0.5 mm pitch agree with S75 and SL75. A 19 × 19 grid spans 9 mm between the outer centers. The best fit for W2182 is **BGA259**. USITC exhibit CX-2164 independently lists an ATI 10 × 10 mm 259-lead BGA qualification report without identifying W2182. <https://www.usitc.gov/publications/337/Pub_4282vol2_of_2.pdf#page=126>
- N3801 spans 257–259 units on C81, S75, SL75 and EL71, about 8.2 × 8.2 mm. The outer land centers span about 6.7 mm. The 30 internal lands have different pitches along the two axes (about 1.1 and 0.9 mm). The SL75 and EL71 N3911 rows span 173 and 172 units across 11 intervals, consistent with the same scale at 0.5 mm pitch. **LGA54** is a footprint estimate for both parts. Their signal assignments differ.
- CX75 pp. 25/27 D3501 spans 255 units compared with 202 units for eight 0.8 mm intervals of D1201. This gives an outline near 8.1 mm and a ball pitch of 0.5 mm (204 units across 13 intervals). On S65 p. 25 the D3501 pitch also measures 0.5 mm relative to D1203. The four complete outer rings contain 14 × 14 − 6 × 6 = 160 sites. E5 is the only additional land inside the central void.

## Evidence by chip

| Chip map | Package | Evidence |
| --- | --- | --- |
| `2450mhz` | SMD-3 | S65 service list, Z4202 L36145-K280-Y256. CX75 pp. 24 and 26 show a three-net ceramic filter with a T-shaped ground land. |
| `256f-256f-128sd` | QUAD+ 88 | CX70 pp. 9, 14 and 16 D1203. The PCB has 88 lands in a 12 × 8 grid with four central positions absent at each end. All 67 numbered pins match RD48F4000L0YTQ0. See Intel 251902-010 pp. 15 and 18. The density label alone does not identify the fitted part. |
| `3x256mb-1x128m-lf` | SCSP103 | Inferred from SL75 p. 9 D1250. All 84 entries of S75 PF38F4460LVYTB0 recur, including an unlabeled stub at H5. D8 adds VCC_3V where the LVX drawing has RFU. Compare x16D in Intel PF48F4040LVYBQ0.pdf pp. 20–22. This identifies the likely layout only. Supply compatibility and the fitted part remain open. |
| `512mb-128mb` | SCSP105 | Inferred from C81 p. 10 and EL71 p. 8 D1250, E71 p. 9 D1299. D8 N_ALE, E5 N_CLE, H5 D_CLK2, H6 D_WE and M3/M7 strobes identify the M18 x16D layout. E4, F5 and G5 are blank stubs at the three depopulated positions. See Intel 309823-11 pp. 16 and 23. Fitted part unknown. |
| `512mb-1x128m` | SCSP105 | Inferred from S68 p. 8 D1250. D8 N_ALE, E5 N_CLE, H5 D_CLK2, H6 D_WE and M3/M7 strobes identify the M18 x16D layout. E4, F5 and G5 are blank stubs at the three depopulated positions. See Intel 309823-11 pp. 16 and 23. Fitted part unknown. |
| `analogue-switch` | DFN-6 | VS3 pp. 80 and 86 U503. Two rows of three recessed rectangular terminals within the body outline. |
| `blue-tmoon` | VQFN-48 | VS3 pp. 80 and 86 U1001. PMB8761 pin layout including pad 49. Supply numbering differs. <https://www.infineon.com/export/sites/default/media/downloads/Communication.pdf#page=20> |
| `bp-filter-2450mhz` | SMD-6 | C81 pp. 26, 29 and 31 Z5100. Six contacts in two rows of three, with two longer ground lands. |
| `brf6150` | Ultra-Thin MicroStar BGA64 | TI product bulletin, 4.5 × 4.5 mm. D5100 has an 8 × 8 grid. <https://www.ti.com/pdfs/vf/wireless/brf6150bulletin.pdf#page=1> |
| `bright6pl` | BGA72 | E71 pp. 29 and 31 D5932. Nine rows and columns minus a 3 × 3 central void, matching all 72 schematic positions. |
| `buffer` | SON-5 | VS3 pp. 80 and 86 U603 and U602. Identical five-terminal outlines with three lands along one edge and two on the opposite edge. The drawings are rotated relative to each other. |
| `c0cbcac00291` | SON-6 | VS3 pp. 82 and 88 U3004 and U3009. Identical compact outlines, three lands along each long edge. Pin assignments match R1114D. The exact ordering codes are unknown. <https://www.nisshinbo-microdevices.co.jp/en/products/ldo-linear-regulator/spec/?product=r1114> |
| `c0cbcac00316` | SON-6 | VS3 pp. 82 and 88 U3004 and U3009. Identical compact outlines, three lands along each long edge. Pin assignments match R1114D. The exact ordering codes are unknown. <https://www.nisshinbo-microdevices.co.jp/en/products/ldo-linear-regulator/spec/?product=r1114> |
| `c0cbcad00096` | SON-6 | VS3 pp. 82 and 88 U3005. Two rows of three flush contacts. R1163D pinout including ECO at 4. <https://www.nisshinbo-microdevices.co.jp/en/products/ldo-linear-regulator/spec/?product=r1163> |
| `c0cbcbc00204` | SON-6 | VS3 pp. 80 and 86 U903. The outline and five known pins are consistent with SON1612-6 on R1114D. Pin 4 is unspecified. <https://www.nisshinbo-microdevices.co.jp/en/products/ldo-linear-regulator/spec/?product=r1114> |
| `c0dbzld00001` | DFN-6 | VS3 pp. 82 and 88 U3002. Three recessed contacts per side plus central ground pad 7. |
| `c0ebe0000552` | SOT-23-5 | VS3 pp. 80 and 86 U901. Five leads, ZXCT1010 pin assignment and outline. <https://www.thierry-lequeu.fr/data/ZXCT1010.pdf#page=4> |
| `c0jbaz002561` | SON-5 | VS3 pp. 80 and 86 U603 and U602. Identical five-terminal outlines with three lands along one edge and two on the opposite edge. The drawings are rotated relative to each other. |
| `c1ab00002337` | BGA176 | VS3 p. 82 U3001. A–R by 1–15 with 176 assigned sites and a 7 × 7 central void. See placement on p. 88. |
| `c1bb00000885` | QFN-8 | VS3 pp. 80 and 86 U502. Two contacts per side and ground pad 9. |
| `c1bb00001078` | QFN-32 | VS3 pp. 80 and 86 U501. YMU762 pin diagram matches the melody interface and the four rows of eight terminals. <https://forum.motofan.ru/index.php?act=Attach&id=280645&type=post#page=2> |
| `c1cb00001987` | SMD-21 | VS3 pp. 81 and 86 U102. Twenty perimeter lands plus the large central ground pad numbered 21. |
| `c1cb00002010` | VQFN-48 | VS3 pp. 81 and 86 U101. Four rows of 12 terminals and center pad. SMARTi pin layout, compare PMB6270. |
| `c1cb00002068` | VQFN-48 | VS3 pp. 80 and 86 U900. All 49 terminal assignments match PMB6812 including ground pad 49. |
| `cm1431-08` | WDFN-16 | onsemi CM1431-08DF and -08DE. KE970 p. 151 calls it TDFN. Pad 17 is ground. <https://www.onsemi.com/download/data-sheet/pdf/cm1431-d.pdf#page=1> |
| `cop8tac5xlq8-rom` | LLP-32 | SK65 D3401, contacts 1–32. Service list p. 3 COP8TAC5FLQ8CMG. National COP8 package code LQ denotes LLP. <https://media.digikey.com/pdf/Data%20Sheets/National%20Semiconductor%20PDFs/COP8TAB9.pdf#page=2> |
| `cy8c21434` | QFN-32 | Infineon CY8C21434, KE800 p. 91 U101 has 32 leads plus center pad. <https://www.infineon.com/part/CY8C21434-24LQXIT> |
| `dbf71b001` | SMD 2.5x2.0 mm | KE260 p. 163 FL201, SFSY0021401. |
| `dbf71b601` | SMD 2.0x1.25 mm | KE600 p. 157 FL201, KE820 p. 147 FL101, KE850 p. 168 FL401, SFDY0001601. |
| `dbf81g601` | SMD 2.0x1.25 mm | KE800 p. 126 FL602 SFSY0028001, height 1.0 mm. |
| `em-0611` | SMD 1.8x1.2 mm | KE970 p. 145 U601 and U602 EUSY0311501, four-terminal Hall sensors. |
| `em-0781-t5` | SON-4 | AKM EM-0781, SON drawing. KE970 p. 118 U301. <https://www.allelcoelec.pl/datasheets.d7/em0781.pdf> |
| `em-6681-t3` | SOT-23-3 | KE260 p. 165 U203 and KE600 p. 164 U402 give three leads and 3.0 × 3.1 × 1.0 mm. EM-6681 distributor listing. Numbering remains unknown. <https://tonarism-online.jp/item/index.php?maker=AKM&now=4> |
| `emif03` | Flip Chip 8 | S65 p. 12 Z1601, SK65 p. 12 Z1601 and SL65 p. 13 Z1605. EMIF03 SIM 3 × 3 bump map with A1 absent. <https://mm.digikey.com/Volume0/opasdata/d220001/medias/docus/1/EMIF03-SIM01F2.pdf#page=1> |
| `emif05mux` | CSP17 | C81 p. 13 and S75 p. 13 Z1501, identical 6/5/6 staggered contact pattern. ST EMIF05-MUX02F2 listed as CSP. <https://www.ic-components.se/products/STMicroelectronics/EMIF05-MUX02F2.jsp> |
| `emif05mux02-lf` | CSP17 | C81 p. 13 and S75 p. 13 Z1501, identical 6/5/6 staggered contact pattern. ST EMIF05-MUX02F2 listed as CSP. <https://www.ic-components.se/products/STMicroelectronics/EMIF05-MUX02F2.jsp> |
| `emif07-usb01f2-lf` | Flip Chip 25 | C72 Z1500, 5 × 5 sites. ST flip-chip device list includes EMIF07-USB01F2. <https://www.anglia.com/registration/pcn_ptn/docs/pcn/PpPrdtLst_5985.pdf#page=1> |
| `exsk0004103` | SMD 3.2x2.5 mm | KE770 p. 137 X401, height 1.05 mm. |
| `exsk0005603` | SMD 3.2x2.5 mm | KE820 p. 155 and KE970 p. 157 X401, height 0.9 mm. |
| `exsk0007301` | SMD 3.2x2.5 mm | KE260 p. 161 X500, KE800 p. 134 X501, height 0.9 mm. |
| `fem-epcos-mo27c` | SMD-18 | C72 pp. 5, 15 and 17 D4031. Perimeter contacts, with a split land at the left. The schematic groups seven grounds. |
| `flash-256mbx16` | QUAD+ 88 | S65 pp. 8, 24 and 25 D1203. The PCB has 88 lands in a 12 × 8 grid with four central positions absent at each end. All 67 numbered pins match RD48F4000L0YTQ0. See Intel 251902-010 pp. 15 and 18. The density label alone does not identify the fitted part. |
| `flash-memory` | BGA103 | VS3 pp. 80 and 86 U504, complete x16D 103-site pattern including DU and RFU. |
| `h1d2605b0005` | SMD 3.2x2.5 mm | VS3 pp. 81 and 86 U401. Estimated from the 212 × 166 outline relative to U101 (464 units for 7 mm) on the same drawing. The oscillator footprint has eight lands. Only four terminals have schematic assignments. |
| `hd155153np` | QFN-48 | C81 pp. 29 and 31 N3911, S75 pp. 30 and 32. Four rows of twelve leads under the body and center pad 49. |
| `hd155155npeb` | QFN-48 | C65 pp. 21 and 23 N3921. Twelve contacts per side and exposed pad 49. HD155155NPQFN48PS570 listing. <https://www.canics.com/catalog/h/79.html> |
| `hd155165bp-lf` | BGA57 | Siemens A38 repair manual §6.3.3, same 57 contacts on C75 D903. <https://firmware.center/firmware/Siemens/A38%20%28Jasper%29/Service%20Docs/TD_Repair_L3%20_Theory%20of%20Operation_A38_R1.0.pdf#page=15> |
| `hhm1518a1-1710-1910mhz` | SMD-6 | C72 pp. 5, 15 and 17 Z4011 and Z4012. Two rows of three terminations. Dimensions of other suffixes are not assumed. |
| `hhm1524b2-880-915mhz` | SMD-6 | C72 pp. 5, 15 and 17 Z4011 and Z4012. Two rows of three terminations. Dimensions of other suffixes are not assumed. |
| `hhm1541e1-2450mhz` | SMD 2.0x1.25 mm | TDK HHM1541E1 mechanical drawing, 6 terminals. CX75 pp. 24 and 26 Z4200. <https://www.y-ic.it/datasheet/00/HHM1541E1.pdf#page=2> |
| `hwxq521` | LGA36 | C75 and CF75 pp. 16 and 18 D902. Two rows of eight and two columns of four surround twelve inner lands. The symbol has 15 individual contacts and 21 grounds. |
| `ic-fem-hitachi` | SMD-18 | C65 pp. 10, 21 and 23 N3901. Perimeter footprint with 18 contacts, six grouped grounds. |
| `ic-fem-tdk-gsm900-1800-1900` | SMD-18 | S65 pp. 21, 24 and 25 N3901. Perimeter contacts and six grouped grounds. |
| `icve10054e250r201fr` | SMD 1.6x0.8 mm | Innochips product dimensions. KE260 p. 163 FL400. <https://datasheet4u.com/pdf-down/I/C/V/ICVE10054E250R201FR-INNOCHIPS.pdf#page=2> |
| `icve10184e070r100fr` | SMD 1.6x0.8 mm | ICVE10 series 1608 outline, resistor and capacitor options vary. KE260 p. 151 FL600 and p. 163 FL406, KE600 p. 157 FL501, KE850 p. 164 FL301. <https://datasheet4u.com/pdf/1303168/ICVE10184E070R100FR.pdf#page=2> |
| `icve10184e070r101fr` | SMD 1.6x0.8 mm | ICVE10 series 1608 outline, resistor and capacitor options vary. KE260 p. 151 FL600 and p. 163 FL406, KE600 p. 157 FL501, KE850 p. 164 FL301. <https://datasheet4u.com/pdf/1303168/ICVE10184E070R100FR.pdf#page=2> |
| `icve10184e150r101fr` | SMD 1.6x0.8 mm | ICVE10 series 1608 outline, resistor and capacitor options vary. KE260 p. 151 FL600 and p. 163 FL406, KE600 p. 157 FL501, KE850 p. 164 FL301. <https://datasheet4u.com/pdf/1303168/ICVE10184E070R100FR.pdf#page=2> |
| `icve10184e150r500fr` | SMD 1.6x0.8 mm | ICVE10 series 1608 outline, resistor and capacitor options vary. KE260 p. 151 FL600 and p. 163 FL406, KE600 p. 157 FL501, KE850 p. 164 FL301. <https://datasheet4u.com/pdf/1303168/ICVE10184E070R100FR.pdf#page=2> |
| `icve21184e070r100` | SMD 2.03x1.27 mm | ICVE21 series outline. KE600 p. 162 FL505–FL507. <https://datasheet4u.com/pdf-down/I/C/V/ICVE21184E150R101FR-INNOCHIPS.pdf#page=2> |
| `icve21184e150r101fr` | SMD 2.03x1.27 mm | ICVE21 series outline. KE600 p. 162 FL505–FL507. <https://datasheet4u.com/pdf-down/I/C/V/ICVE21184E150R101FR-INNOCHIPS.pdf#page=2> |
| `ip4044cx8-lf` | CSP8 | NXP SIM card protection table, 1.41 × 1.41 mm CSP. Eight sites on Siemens Z1601. <https://www.mouser.com/catalog/specsheets/75017090.pdf#page=30> |
| `ip4051cx11` | WLCSP11 | NXP OL-IP4051CX11, 11 bumps. <https://www.nxp.com/packages/search?q=IP4051CX11> |
| `ip4051cx11-lead` | WLCSP11 | NXP OL-IP4051CX11, 11 bumps. <https://www.nxp.com/packages/search?q=IP4051CX11> |
| `ip4559cx25` | BGA25 | IP4559CX25/LF distributor listing and C65 Z1500 5 × 5 grid. Bump technology unspecified. <https://en.zppcba.com/57939.html> |
| `j2fz00000007` | LGA20 | VS3 pp. 81 and 86 U103. Sixteen perimeter lands plus four interior grounds. |
| `j2ge00000012` | SMD-6 | VS3 pp. 81 and 86 U105 and U106. Six side terminals in two rows of three. An additional central PCB land has no schematic number. |
| `j2zz00000060` | SMD-6 | VS3 pp. 81 and 86 U105 and U106. Six side terminals in two rows of three. An additional central PCB land has no schematic number. |
| `k4m64163pg-bg1l` | FBGA54 | Samsung K4M64163PG. C65 pp. 20 and 22 D1201 has two 3 × 9 arrays. The schematic omits E2 and G1. Related RG1L listing. <https://shop.tvsat.com.pl/pl/p/10szt-K4M64163PG-RG1L-64MBit-SDRAM-SMD-BGA54-SAMSUNG/21060> |
| `k4m64163pg-rg` | FBGA54 | Samsung K4M64163PG. C65 pp. 20 and 22 D1201 has two 3 × 9 arrays. The schematic omits E2 and G1. Related RG1L listing. <https://shop.tvsat.com.pl/pl/p/10szt-K4M64163PG-RG1L-64MBit-SDRAM-SMD-BGA54-SAMSUNG/21060> |
| `lfb212g45sg8a166` | SMD 2.0x1.25 mm | KE260 p. 163 FL200, KE820 p. 147 FL100, SFCY0000901. <https://www.digikey.com/en/products/detail/murata-electronics/LFB212G45SG8A166/2589975> |
| `lm2733` | SOT-23-5 | TI DBV. <https://www.ti.com/lit/ds/symlink/lm2733.pdf> |
| `lm2770` | WSON-10 | TI DSC, exposed pad is terminal 11. <https://www.ti.com/lit/ds/symlink/lm2770.pdf> |
| `lm4934itl` | DSBGA42 | LM4934 figure 3 and KE850 p. 123 U205, 7 × 6 array. No assumption about RL versus ITL height. <https://media.digikey.com/pdf/Data%20Sheets/Texas%20Instruments%20PDFs/LM4934.pdf#page=3> |
| `lm4946sqx` | WQFN-24 | TI RTW, exposed pad is terminal 25. KE600 p. 160 U301. <https://www.ti.com/lit/ds/symlink/lm4946.pdf> |
| `lmsp43qa-539-temp` | SMD 4.5x3.2 mm | KE260 p. 157 FL500. SFAY0008601 FEM, size code 4532. |
| `lmsp55ha-308` | LGA36 | C75 and CF75 pp. 16 and 18 D902. Two rows of eight and two columns of four surround twelve inner lands. The symbol has 15 individual contacts and 21 grounds. |
| `lp1986-2-2-85v` | BGA8 | CX70 pp. 6, 15 and 17 N3600. The drawing shows eight round sites on a 3 × 3 grid with the center vacant. The schematic uses numeric pin labels. |
| `lp3985itlx-2-5v` | DSBGA5 | TI ITLX option, YZR. EL71 service parts list p. 5 also specifies USMD5 for N3500. <https://www.ti.com/lit/ds/symlink/lp3985.pdf> |
| `lp3985itlx-2-9` | DSBGA5 | TI ITLX option, YZR. EL71 service parts list p. 5 also specifies USMD5 for N3500. <https://www.ti.com/lit/ds/symlink/lp3985.pdf> |
| `lshs-m085fe` | SMD 5.4x3.2 mm | KE770 p. 134 and KE970 p. 155 FL401, SFAY0009001. LG specifies 5.4 × 3.2 × 1.2 mm. |
| `mozart` | BGA196 | Siemens D1300, 14 × 14 grid. 148 individual balls plus 21 NC and 27 VSS account for all 196. E71 parts list p. 5 explicitly names BGA196 for the boost variant. |
| `mozart-d1094da` | BGA196 | Siemens D1300, 14 × 14 grid. 148 individual balls plus 21 NC and 27 VSS account for all 196. E71 parts list p. 5 explicitly names BGA196 for the boost variant. |
| `mozart-plus` | BGA196 | Siemens D1300, 14 × 14 grid. 148 individual balls plus 21 NC and 27 VSS account for all 196. E71 parts list p. 5 explicitly names BGA196 for the boost variant. |
| `mozart-plus-twigo4-plus` | BGA196 | Siemens D1300, 14 × 14 grid. 148 individual balls plus 21 NC and 27 VSS account for all 196. E71 parts list p. 5 explicitly names BGA196 for the boost variant. |
| `mozart-twigo4` | BGA196 | Siemens D1300, 14 × 14 grid. 148 individual balls plus 21 NC and 27 VSS account for all 196. E71 parts list p. 5 explicitly names BGA196 for the boost variant. |
| `nc7sp00l6x` | MicroPak-6 | Fairchild MAC06A. <https://sm0vpo.com/_pdf/NC/NC7SP00.pdf#page=1> |
| `nc7sz08l6x` | MicroPak-6 | onsemi ordering information, L6X. <https://www.onsemi.com/download/data-sheet/pdf/nc7sz08-d.pdf#page=6> |
| `nc7wb66k8x` | 8-LEAD US8 | Fairchild MAB08A, K8X. <https://xonstorage.blob.core.windows.net/pdf/onsemiconductor_nc7wb66k8x_apr22_xonlink.pdf#page=2> |
| `pf08140b` | LGA36 | C65 pp. 21 and 23 and C72 pp. 15 and 17 N3981. A 6 × 6 land grid accounts for ten individual contacts and 26 grounds. |
| `pf08143b` | LGA36 | C65 pp. 21 and 23 and C72 pp. 15 and 17 N3981. A 6 × 6 land grid accounts for ten individual contacts and 26 grounds. |
| `pf09026b` | LGA54 | C81 pp. 22/29/31, S75 pp. 23/30/32 and SL75 pp. 23/30/32 N3801. The footprint has 24 perimeter lands and a 5 × 6 inner array. The symbol accounts for 53 contacts (16 individual plus 37 grouped grounds). The extra land has no confirmed assignment. |
| `pf09036b` | LGA49 | E71 pp. 26, 29 and 31 D5933. 7 × 7 lands match 17 individual contacts, 7 grounds and 25 NC. The service list identifies an alternate PF09039B. |
| `pf38f4460lvytb0` | SCSP103 | EMP300 device list, exact part number, SCSPX16HP. <https://assets.tequipment.net/assets/1/26/Documents/EMP300SupportedDevices.pdf#page=48> |
| `pmb8761-bluemoon` | PG-VQFN-48 | Infineon PMB 8761 G, 48 leads and exposed pad. <https://www.infineon.com/export/sites/default/media/downloads/Communication.pdf#page=20> |
| `qcpm8861` | LGA54 | EL71 pp. 19/25/27 N3801. The footprint has 24 perimeter lands and a 6 × 5 inner array. Pin 17 is GND(1). Counting it once within GND(1:38) gives 16 other pins plus 38 grounds. Group membership is inferred. |
| `rd48f4000l0ytq0` | QUAD+ 88 | Intel L18 251902-010 pp. 15, 18, 105 and programmer listing for the exact part, FBGA88. C65 p. 15 D1203. <https://device.report/m/804ce94a6a3c3b69c7290464dc29bbef070785d9daf3c61ad65e8ed5d4a073c4.pdf#page=149> |
| `rf3158` | QFN-23 | KE260 p. 160 U501, KE600 p. 160 U601, KE770 p. 136 U402, KE820 p. 155 U401. SMPY0010501, 6 × 6 mm. |
| `rz38f4060l0ytb0` | SCSP103 | CX75 p. 9 D1201. Numonyx 317623-15 table 30 lists 105 balls for code B, but the LX-specific drawings on pp. 9–11 specify 103. All 82 named sites fit fig. 4, with E4, E5, F5, G5 and H5 absent. The related PF38F4060L0YB is listed as SCSP103. Exact RZ variant inferred. <https://docs.rs-online.com/2916/0900766b8105f8be.pdf#page=118> |
| `s1d13716b01-l` | PFBGA112 | Epson X53AC001 rev 1.01 p. 2 and CX70 pp. 15 and 17 D3601. A central 3 × 3 void in the 11 × 11 layout selects the 112-ball version. |
| `s1d13716b02-l` | PFBGA112 | Epson X53AC001 rev 1.01 p. 2. C65 pp. 21 and 23 D3601 has 11 × 11 lands minus a 3 × 3 void, excluding the 121-ball option. |
| `s1d13716b02-lf` | PFBGA112 | Epson X53AC001 rev 1.01 p. 2 and C72 pp. 15 and 17 D3601. The 112-pad array is also visible on C75 p. 18. |
| `s1d13732b01` | FCBGA160 | Epson X55AC001 rev 2.01 p. 2 specifies 160 pins for the family. S65 pp. 19 and 25 D3501 has a 14 × 14 grid with a 6 × 6 void plus one NC3 land at E5 (161 lands). Whether E5 has a ball on this revision is unresolved. |
| `s1d13732b03` | FCBGA160 | Epson X55AC001 rev 2.01 p. 2 specifies 160 pins for the family. CX75 pp. 20, 25 and 27 D3501 has a 14 × 14 grid with a 6 × 6 void plus one NC3 land at E5 (161 lands). Whether E5 has a ball on this revision is unresolved. |
| `sacc-s-b00b10b` | BGA100 | CX75 pp. 25 and 27 D3300. Solid 10 × 10 array and 39 explicit sites plus 61 grouped terminals. |
| `sky77340` | SMD 6x8 mm | Skyworks ordering information. KE800 p. 133 U502 and KE970 p. 157 U402, SMPY0012301. <https://www.skyworksinc.com/-/media/SkyWorks/Documents/Products/301-400/200147a.pdf#page=27> |
| `stf203-22-tc` | SC70-6 | KE260 p. 160 U207, KE600 p. 160 U404, KE770 p. 141 U209. EDTY0006501 SC70-6L. |
| `tea5761uk` | WLCSP34 | Philips TEA5761UK table 2. <https://dtsheet.com/doc/206437/philips-tea5761uk> |
| `w2182` | BGA259 | C81 pp. 29/31, S75 pp. 30/32 and SL75 pp. 29/31 D5400. All three 19 × 19 patterns match site by site after rotation. Of 259 lands, 231 have schematic assignments. The remaining 28 include A4–A14 and B4–B14. Ball population unknown. |
| `yghf-s006a` | SMD-26 | KE800 pp. 88, 96 and 131 FL501. The 26-terminal symbol and SFAY0007201 quad-band module agree with KE820 FL308 and KE850 U401. The KE800 overview on p. 18 describes a different module. |
| `yghf-s006t` | SMD-26 | KE600 pp. 125, 128 and 157 FL601. The 26-terminal front end is listed as SFAY0007203, tri-band. |
