# Liste des PID OBD (mode 01), DID (mode 22) et adresses RAM (mode 23)  LFH9EE

ECU Mazda MX-5 NC LFH9EE (SH7058). Tout ce qui suit provient du programme Ghidra ouvert (ROM de test `lfh9ee_test.bin`) et des analyses pr�c�dentes.

L�gende :
-  = lu directement dans le code ;
- =� = d�duit, � confirmer sur la voiture ;
- � = norme SAE J1979 ou nom communautaire, non v�rifi� dans le code.

---

## 0. Comment lire les tableaux

### 0.1 Requ�tes et r�ponses

| Mode | Requ�te (CAN `0x7E0` ou `0x7DF`) | R�ponse (CAN `0x7E8`) |
|---|---|---|
| 01 | `01 PID` | `41 PID donn�es&` |
| 22 | `22 DID_H DID_L` | `62 DID_H DID_L donn�es&` |
| 23 | `23` + adresse + longueur (format exact =�, voir [KWP2000_LFH9EE.md](KWP2000_LFH9EE.md) �7.1) | `63` + octets lus |

Notations des formules : A = 1er octet de donn�es, B = 2e octet, etc. ; � u16 � = (A�256 + B) ; � s16 � = u16 sign� (compl�ment � deux).

### 0.2 Table des PID/DID dans la ROM 

- Une seule table sert les modes 01 et 22 : `OBD_Service22_PIDLookup` (`0x00083216`) parcourt la table situ�e � `0x00083C54`.
- Elle compte **148 entr�es de 16 octets** ; le nombre d'entr�es est stock� � `0x00084594` (= 0x94).
- Format d'une entr�e : `[+0] identifiant u16`, `[+2] taille de la r�ponse`, `[+3] drapeaux d'acc�s`, `[+8] adresse du handler`.
- Identifiant < 0x100 : PID mode 01. Identifiant e 0x100 : DID mode 22.
- Si l'identifiant est absent de la table, `OBD_SendNRC` (`0x00079F7A`) renvoie `7F 22 31`.

### 0.3 Fonctions de mise � l'�chelle 

Le code convertit toujours une grandeur physique en entier avec la formule `brut = (valeur  offset) / pas + 0,5`, puis borne le r�sultat. La valeur physique se retrouve donc par **`valeur = brut � pas + offset`**.

| Fonction | Adresse | Sortie |
|---|---|---|
| `Math_Scale_Float_Clamped` | `0x000024D0` | u8, born� 0255 |
| `Math_Scale_Float_To_u16` | `0x00002490` | u16, born� 065535 |
| `Math_Scale_Float_To_s16` | `0x00079E90` | s16, arrondi sym�trique |

### 0.4 Format des tensions capteurs 

- Les registres A/N bruts copi�s en RAM � `0xFFFF4Cxx` sont **cadr�s � gauche sur 16 bits** (convertisseur 10 bits du SH7058). On a donc V = brut � 5 / 65536. Les DID `0xFF20`, `0xFF23` et `0xFF28` font eux-m�mes `>> 6` sur ces valeurs, ce qui le confirme.
- Le bloc `0xFFFF710C``0xFFFF711E` contient des valeurs **10 bits cadr�es � droite** (01023). On a donc V = brut � 5 / 1024. Le mode 01 les convertit avec le pas `0.0048828125` (= 5/1024).

---

## 1. Mode 01  PID OBD-II standards

Les handlers `OBD_PID_01_*` appellent un � getter � qui lit la RAM et applique l'�chelle SAE. Les 40 PID mode 01 pr�sents dans la table sont list�s ci-dessous.

### 1.1 Support, statut et identification

| Nom | Mode | PID | Scaling | Min | Max | Description |
|---|---|---|---|---|---|---|
| PIDs support�s 0120 | 01 | `0x00` | bitmap 32 bits |  |  |  Constante ROM `0x00084C58` = `BE 3F A8 13`. Handler `OBD_PID_01_PIDS_00_1F` (`0x0007F9E6`) |
| PIDs support�s 2140 | 01 | `0x20` | bitmap 32 bits |  |  |  ROM `0x00084C5C` = `80 15 B0 11`. Handler `OBD_PID_01_PIDS_21_40` (`0x0007FA0A`) |
| PIDs support�s 4160 | 01 | `0x40` | bitmap 32 bits |  |  |  ROM `0x00084C60` = `FA D0 00 00`. Handler `OBD_PID_01_PIDS_41_60` (`0x0007FA2E`) |
| Statut moniteurs depuis effacement | 01 | `0x01` | 4 octets de bits � |  |  | MIL, nombre de DTC, moniteurs support�s/termin�s. `OBD_PID_01_MS_DTC_CLEARED` (`0x0007FFE4`) � `OBD_PID01_MonitorStatus_Get` (`0x00077B68`) |
| DTC du freeze frame | 01 | `0x02` | code DTC u16 |  |  | `OBD_PID_01_FreezeFrameDTC` (`0x0007FD06`) � `OBD_PID02_FreezeFrameDTC_Getter` (`0x0007766A`) |
| Capteurs O2 pr�sents | 01 | `0x13` | bitmap |  |  |  Constante ROM `0x000DC7F1` = `0x03` : banc 1 sonde 1 + banc 1 sonde 2. `OBD_PID13_O2Present_Get` (`0x00077F10`) |
| Norme OBD | 01 | `0x1C` | �num�r� |  |  |  Constante ROM `0x000DC7F2` = `0x06` (EOBD). `OBD_PID1C_OBDStandard_Get` (`0x00077F32`) |
| Statut moniteurs du cycle | 01 | `0x41` | 4 octets de bits � |  |  | `OBD_PID_01_MS_DRIVE_CYCLE` (`0x0007FF3A`) |
| Temps depuis d�marrage | 01 | `0x1F` | u16 s | 0 | 65535 s |  `RAM_g_wEngine_RunTime_s` (`0xFFFF905C`), born� � 0xFFFF. `OBD_PID1F_RunTime_Get` (`0x00077F38`) |
| Distance avec MIL allum� | 01 | `0x21` | u16 km | 0 | 65535 km |  `RAM_g_fDist_MIL_On_km` (`0xFFFF279C`), lecture verrouill�e. `OBD_PID21_MIL_Distance_Get` (`0x00077F66`) |
| Cycles de chauffe depuis effacement | 01 | `0x30` | A | 0 | 255 |  `OBD_WarmUpsSinceClear_Count` (`0x00087110`), born� � 255. `OBD_PID30_WarmUps_Get` (`0x00078074`) |
| Distance depuis effacement | 01 | `0x31` | u16 km | 0 | 65535 km |  `RAM_g_fDist_SinceDTCClear_km` (`0xFFFF27A4`). `OBD_PID31_DistSinceClear_Get` (`0x00078096`) |

### 1.2 R�gime, vitesse, temp�ratures

| Nom | Mode | PID | Scaling | Min | Max | Description |
|---|---|---|---|---|---|---|
| RPM | 01 | `0x0C` | u16 � 0.25 tr/min | 0 | 16383.75 |  `g_fRPM_Filtered` (`0xFFFF6D5C`). `OBD_PID0C_RPM_Get` (`0x00077DE8`) |
| Vitesse v�hicule | 01 | `0x0D` | A km/h | 0 | 255 |  `RAM_g_fVSS_Selected_kmh` (`0xFFFF6D04`). `OBD_PID0D_VSS_Get` (`0x00077E04`) |
| ECT (liquide de refroidissement) | 01 | `0x05` | A  40 �C | 40 | 215 |  `RAM_g_fECT_Reported_degC` (`0xFFFF4CD4`). `OBD_PID05_ECT_Get` (`0x00077D8E`) |
| IAT (air admission) | 01 | `0x0F` | A  40 �C | 40 | 215 |  `RAM_g_fIAT_Reported_degC` (`0xFFFF4CC4`). `OBD_PID0F_IAT_Get` (`0x00077E36`) |
| Temp�rature ambiante | 01 | `0x46` | A  40 �C | 40 | 215 |  `RAM_g_fAmbientAirTemp_degC` (`0xFFFF8FF8`). `OBD_PID46_AmbientTemp_Get` (`0x00078360`) |
| Temp�rature catalyseur B1S1 | 01 | `0x3C` | u16 � 0.1  40 �C | 40 | 6513.5 |  Valeur mod�lis�e `RAM_g_fCatTemp_B1S1_degC` (`0xFFFF777C`). `OBD_PID3C_CatTemp_Get` (`0x000780F6`) |

### 1.3 Air et charge

| Nom | Mode | PID | Scaling | Min | Max | Description |
|---|---|---|---|---|---|---|
| Charge calcul�e | 01 | `0x04` | A � 100/255 % | 0 | 100 |  `Load_Compute_NormalizedRatio` (`0x00077CEC`) : densit� `Air_Density_g_cm3` (`0x000CA964`) � `g_fLoad_Normalized` (`0xFFFF6EC8`) � 100 / (`g_fLoad_Limit` (`0xFFFF6E60`) � `g_fLoad_Factor2` (`0xFFFF6ECC`)). Vaut 0 au d�marrage (`RAM_g_bEngine_CrankMode` (`0xFFFF6D88`)) |
| Charge absolue | 01 | `0x43` | u16 � 100/255 % | 0 | 25700 |  `g_fLoad_Normalized` (`0xFFFF6EC8`), 1.0 = 100 %. 0 au d�marrage. `OBD_PID43_AbsLoad_Get` (`0x000782A0`) |
| MAP | 01 | `0x0B` | A kPa | 0 | 255 |  `g_fMAP_Pressure_kPa` (`0xFFFF50CC`). `MAP_Pressure_To_ScaledInt` (`0x00077DD4`) |
| MAF | 01 | `0x10` | u16 � 0.01 g/s | 0 | 655.35 |  `g_fLoad_FromMAF` (`0xFFFF6E78`). 0 au d�marrage. `OBD_PID10_MAF_Get` (`0x00077E4C`) |
| Pression atmosph�rique | 01 | `0x33` | A kPa | 0 | 255 |  `RAM_g_fBaro_kPa` (`0xFFFF4F64`). `OBD_PID33_Baro_Get` (`0x000780B4`) |

### 1.4 Carburant et lambda

| Nom | Mode | PID | Scaling | Min | Max | Description |
|---|---|---|---|---|---|---|
| Fuel System Status | 01 | `0x03` | 2 octets �num�r�s |  |  |  0x01 boucle ouverte (non pr�te), 0x02 boucle ferm�e, 0x04 boucle ouverte (conduite/d�c�l�ration), 0x08 boucle ouverte (d�faut), 0x10 boucle ferm�e (d�faut). `OBD_PID01_03_BuildResponse` (`0x0007768A`). D�tail : [FUELSYS_STATUS_LFH9EE.md](FUELSYS_STATUS_LFH9EE.md) |
| STFT banc 1 | 01 | `0x06` | (A  128) � 100/128 % | 100 | 99.2 | � ROM de test : le getter a �t� d�tourn� vers `FuelTrim_LTFT_CAN_Encode` (`0x000FC7BC`), qui renvoie la correction totale STFT+LTFT. ROM d'origine : `RAM_g_fSTFT_pct` (`0xFFFF75E0`), pas 0.78125, offset 100 |
| LTFT banc 1 | 01 | `0x07` | (A  128) � 100/128 % | 100 | 99.2 |  `RAM_g_fLTFT_pct` (`0xFFFF75F0`). `OBD_PID07_LTFT_Get` (`0x00077DBC`) |
| Tension O2 B1S2 (aval) | 01 | `0x15` | A � 0.005 V ; B = 0xFF | 0 | 1.275 V |  `RAM_g_fO2S12_Voltage` (`0xFFFF8774`). L'octet B (trim) vaut toujours 0xFF = non utilis�. `OBD_PID15_O2S12_Voltage_Get` (`0x00077F16`) |
| Lambda AFS + courant B1S1 | 01 | `0x34` | � = u16(AB) � 2/65536 ; I = u16(CD)/256  128 mA | � 0 / 128 mA | � 2 / +128 mA |  � : `RAM_g_fAFS_EqRatio_Reported` (`0xFFFF6E34`). Courant : `RAM_g_fAFS_Current_Filtered_mA` (`0xFFFF582C`). `OBD_PID34_EqRatio_Get` (`0x000780C8`), `OBD_PID34_Current_Get` (`0x000780DE`) |
| Lambda command� | 01 | `0x44` | u16 � 2/65536 | 0 | 2 |  `g_fSTFT_FIFO_Current` (`0xFFFF7880`). Le nom Ghidra de cette variable est � revoir : le PID 0x44 la publie comme consigne lambda. `OBD_PID44_CmdEqRatio_Get` (`0x00078318`) |
| Purge canister command�e | 01 | `0x2E` | A � 100/255 % | 0 | 100 |  `RAM_g_fEVAP_Purge_Cmd` (`0xFFFF6B94`) � 100 / `RAM_g_fEVAP_Purge_FullScale` (`0xFFFF6BB8`) ; 0xFF si d�nominateur nul. `OBD_PID2E_EvapPurge_Get` (`0x00077FBE`) |
| Niveau carburant | 01 | `0x2F` | A � 100/255 % | 0 | 100 |  `RAM_g_u8FuelLevel_OBD` (`0xFFFF23C8`). `OBD_PID2F_FuelLevel_Get` (`0x0007800C`) |
| EGR command� | 01 | `0x2C` | A � 100/255 % | 0 | 100 |  Calcul� depuis `g_wEGRP_Steps` (`0xFFFF7EE8`) si la calibration `0x000C8FE4` ` 0, sinon 0xFF. `OBD_PID2C_EGR_Commanded_Get` (`0x00077F84`) |

### 1.5 Allumage, papillon, p�dale, �lectrique

| Nom | Mode | PID | Scaling | Min | Max | Description |
|---|---|---|---|---|---|---|
| Avance � l'allumage | 01 | `0x0E` | A/2  64 � | 64 | 63.5 |  `RAM_g_fSparkFinal_Published` (`0xFFFF7AA0`), cylindre 1. `OBD_PID0E_IgnTiming_Get` (`0x00077E1E`) |
| Position papillon | 01 | `0x11` | A � 100/255 % | 0 | 100 |  % de 5 V : V(TP1) � 20, avec V(TP1) = `g_wTP1_Sensor_ADC` (`0xFFFF7118`) � 5/1024. `OBD_PID11_TP_Get` (`0x00077E78`) |
| Papillon relatif | 01 | `0x45` | A � 100/255 % | 0 | 100 |  (V(TP1)  `RAM_g_fTP1_ClosedVoltage_Learned` (`0xFFFF6CA0`)) � 20. `OBD_PID45_RelThrottle_Get` (`0x0007832E`) |
| Papillon B | 01 | `0x47` | A � 100/255 % | 0 | 100 |  (5  V(TP2)) � 20 : TP2 a une pente invers�e. Source `g_wTP2_Sensor_ADC` (`0xFFFF711A`). `OBD_PID47_ThrottleB_Get` (`0x00078376`) |
| P�dale D | 01 | `0x49` | A � 100/255 % | 0 | 100 |  V(APP1) � 20, source `g_wAPP1_Sensor_Voltage` (`0xFFFF711C`). `OBD_PID49_APP_D_Get` (`0x000783AA`) |
| P�dale E | 01 | `0x4A` | A � 100/255 % | 0 | 100 |  V(APP2) � 20, source `g_wAPP2_Sensor_Voltage` (`0xFFFF711E`). `OBD_PID4A_APP_E_Get` (`0x000783D6`) |
| Papillon command� | 01 | `0x4C` | A � 100/255 % | 0 | 100 |  `g_wETC_DSD_Angle_Deg` (`0xFFFF54C0`) � 100 / `Throttle_Angle_Max` (`0x000BB2CC`). `ThrottleAngle_NormalizeToRatio` (`0x00078402`) |
| Tension module | 01 | `0x42` | u16 � 0.001 V | 0 | 65.535 |  `RAM_g_fBattery_Voltage` (`0xFFFF6C5C`). `OBD_PID42_ModuleVoltage_Get` (`0x0007828A`) |

> Le **freeze frame** r�utilise ces getters : `DTC_FreezeFrame_Encode` (`0x00085CAE`) lit 30 PID list�s dans `ROM_FreezeFrame_FieldFormat` (`0x000837F8`).

---

## 2. Mode 22  DID constructeur

108 DID e 0x100 sont pr�sents dans la table. Les noms en majuscules (FUEL_PW, VT_ACT&) viennent de la liste communautaire �. Le scaling indiqu� est celui **lu dans le code** .

Pour les DID � bits, le handler passe l'octet construit � `OBD_Service22_GetSupportedPIDs` (`0x000813E0`), qui le masque selon une table de support avant l'envoi.

### 2.1 Diagnostic, DTC

| Nom | Mode | DID | Scaling | Min | Max | Description |
|---|---|---|---|---|---|---|
| DTC_CNT | 22 | `0x0200` | A | 0 | 255 |  Nombre de DTC m�moris�s. `DTC_Count_ForDID0200` (`0x0008557E`) |
| DTC_CNTD | 22 | `0x0202` | A | 0 | 255 |  Nombre de DTC actifs. `DTC_CountActive` (`0x000855D4`) |

### 2.2 Tensions des capteurs

| Nom | Mode | DID | Scaling | Min | Max | Description |
|---|---|---|---|---|---|---|
| MAP_V | 22 | `0x0900` | u16 / 1024 V | 0 | 4.995 |  = ADC10 � 5, source `g_wMAP_Sensor_Voltage` (`0xFFFF7114`). (La liste communautaire indique �0.001 V : erreur d'environ 2,4 %.) |
| APP1_V | 22 | `0x0914` | u16 / 1024 V | 0 | 4.995 |  ADC10 � 5, `g_wAPP1_Sensor_Voltage` (`0xFFFF711C`) |
| APP2_V | 22 | `0x0915` | u16 / 1024 V | 0 | 4.995 |  ADC10 � 5, `g_wAPP2_Sensor_Voltage` (`0xFFFF711E`) |
| TP1_V | 22 | `0x0917` | u16 / 1024 V | 0 | 4.995 |  ADC10 � 5, `g_wTP1_Sensor_ADC` (`0xFFFF7118`) |
| TP2_V | 22 | `0x0918` | u16 / 1024 V | 0 | 4.995 |  ADC10 � 5, `g_wTP2_Sensor_ADC` (`0xFFFF711A`) |
| MAF_V | 22 | `0x1177` | u16 / 4096 V | 0 | 4.995 |  ADC10 � 20, `g_wMAF_Sensor_Voltage` (`0xFFFF710C`) |
| O2S12_A_V | 22 | `0x1174` | u16 / 1024 V | 0 | 4.995 |  ADC10 � 5 (0xFFFF au-del� de 13107), `g_wO2S12_Analog_Voltage` (`0xFFFF7110`) |
| IAT_V | 22 | `0x114A` | u16 � 5/65536 V | 0 | 5 |  Registre A/N brut cadr� � gauche, `RAM_g_wIAT_Sensor_ADC` (`0xFFFF4CAE`) |
| ECT_V | 22 | `0x114D` | u16 � 5/65536 V | 0 | 5 |  Registre A/N brut, `RAM_g_wECT_Sensor_ADC` (`0xFFFF4CAC`) |
| BARO_V | 22 | `0x16B3` | u16 � 5/65536 V | 0 | 5 |  Registre A/N brut, `g_wBARO_Sensor_Voltage` (`0xFFFF4C8E`). (Liste communautaire : �0.001 V, incompatible avec ce format =�) |
| SCCS_V | 22 | `0xA216` | u16 � 5/65536 V | 0 | 5 |  Commodo du r�gulateur de vitesse, registre A/N brut `RAM_g_wSCCS_Sensor_ADC` (`0xFFFF4CA6`) |
| TPCT | 22 | `0x1169` | u16 � 5/65536 V | 0 | 5 |  Tension papillon ferm� apprise. Source `RAM_g_fTP_Closed_Learned` (`0xFFFF2070`), valeur par d�faut `TP_Closed_Default` (`0x000BB200`) = 10.5 ; convertie en V par � 21 (ROM `0x000BB1BC`). R�sultat sur la voiture : brut � 0.015625 = points ADC 10 bits |
| FF20 | 22 | `0xFF20` | u16 � 5/1024 V | 0 | 5 |  `RAM_g_wADC_DIDFF20` (`0xFFFF4CB0`) >> 6. Voie A/N non identifi�e |
| FF21 | 22 | `0xFF21` | u16 � 5/1024 V | 0 | 5 |  Ligne de base du capteur de cliquetis `RAM_g_wKS_ADC_Baseline` (`0xFFFF4E16`) >> 6 |
| FF23 | 22 | `0xFF23` | u16 � 5/1024 V | 0 | 5 |  Voie AN15 du commodo r�gulateur `g_wCC_Switch_AN15_Raw` (`0xFFFF4C92`) >> 6 |
| FF28 | 22 | `0xFF28` | u16 � 5/1024 V | 0 | 5 |  `RAM_g_wADC_DIDFF28` (`0xFFFF4C78`) >> 6. Voie A/N non identifi�e |

### 2.3 Carburant, lambda, LDP

| Nom | Mode | DID | Scaling | Min | Max | Description |
|---|---|---|---|---|---|---|
| FUEL_PW | 22 | `0x1410` | u16 � 0.008 ms | 0 | 524.28 |  Temps d'injection : `g_fIPW_FloatBuf_OBD` (`0xFFFF73A0`) index� par `g_wIPW_InjPulseWidth_OBD` (`0xFFFF7417`) |
| O2S12_FT | 22 | `0x163E` | s16 � 0.012207 % | 400 | +400 |  Trim de la sonde aval `g_wO2S_Rear_FuelTrim` (`0xFFFF782C`, float) � 100, pas 1.2207e-4 |
| PID_174E (� AFS s�lectionn�) | 22 | `0x174E` | A / 128 | 0 | 1.992 |  `RAM_g_fAFS_EqRatio_Selected_DID174E` (`0xFFFF8848`). En s�rie, identique au DID `0x174F` ; diff�re seulement si la source alternative est forc�e par le service 0x2F |
| PID_174F (� AFS instantan�) | 22 | `0x174F` | A / 128 | 0 | 1.992 |  `RAM_g_fAFS_EqRatio_Instant` (`0xFFFF8830`) |
| PID_1111 | 22 | `0x1111` | u16 brut | 0 | 65535 |  Premier mot de `g_LTFT_BucketTable` (`0xFFFF2A0C`), lecture v�rifi�e (d�faut 0x00FF). R�le exact =� |
| LDP_MON_current | 22 | `0x17F4` | u16 � 5.6098e-7 A | 0 | 0.0368 A |  `g_wLDP_MON_current` (`0xFFFF8E88`, float). Unit� A =� |
| LDP_REF_current | 22 | `0x17F5` | u16 � 5.6098e-7 A | 0 | 0.0368 A |  `g_wLDP_REF_current` (`0xFFFF8E8C`) |
| LDP_IDL_current | 22 | `0x17F7` | u16 � 5.6098e-7 A | 0 | 0.0368 A |  `g_wLDP_IDL_current` (`0xFFFF8E90`) |
| LDP_EVAPCP | 22 | `0x17FA` | u16 � 5.6098e-7 | 0 | 0.0368 |  `g_wLDP_EVAPCP` (`0xFFFF8F80`) |
| LDP_SL_DV | 22 | `0x17F8` | u16 � 5.6098e-7 | 0 | 0.0368 |  `RAM_g_fLDP_SL_DV` (`0xFFFF2458`), lecture v�rifi�e |
| LDP_VSL_FV | 22 | `0x17F9` | u16 � 5.3406e-6 | 0 | 0.35 |  `RAM_g_fLDP_VSL_FV` (`0xFFFF2478`) |
| LDP_VSL_DV | 22 | `0x176B` | u16 � 5.3406e-6 | 0 | 0.35 |  `RAM_g_fLDP_VSL_DV` (`0xFFFF2488`) |
| LDP_VSL_SV | 22 | `0x179A` | u16 � 5.3406e-6 | 0 | 0.35 |  `RAM_g_fLDP_VSL_SV` (`0xFFFF2480`) |
| FP_RELAY_SW | 22 | `0x1718` | bit 0x01 | 0 | 1 |  Relais de pompe � essence `RAM_g_bFuelPump_Relay` (`0xFFFF7F2C`) |

### 2.4 Allumage, cliquetis

| Nom | Mode | DID | Scaling | Min | Max | Description |
|---|---|---|---|---|---|---|
| KNOCKR | 22 | `0x1746` | A � 0.3515625 � | 0 | 89.65 |  Retrait cliquetis `RAM_g_fKR_Retard` (`0xFFFF7C20`). D�tail : [KNOCK_LFH9EE.md](KNOCK_LFH9EE.md) |
| HIDET_SW / LAMBDA_MOD_SW | 22 | `0x1706` | bits |  |  |  bit 0x01 = HiDet actif `RAM_g_bHiDet_Mode` (`0xFFFF7C40`) ; bit 0x40 = source lambda alternative forc�e `RAM_g_bAFS_EqRatio_AltSourceSel` (`0xFFFF8C54`) ; bit 0x80 = `RAM_g_bDID1706_Bit80_Src` (`0xFFFF87BF`), r�le =� |

### 2.5 Calage variable (VCT), papillon, p�dale, ralenti

| Nom | Mode | DID | Scaling | Min | Max | Description |
|---|---|---|---|---|---|---|
| VT_ACT | 22 | `0x16CD` | s16 � 0.0625 � | 2048 | 2047.9 |  Calage r�el `RAM_g_fVCT_ActualAngle` (`0xFFFF81FC`) |
| VT_DIFF | 22 | `0x16CE` | s16 � 0.0625 � | 2048 | 2047.9 |  �cart consigne/r�el `RAM_g_fVCT_AngleError` (`0xFFFF8220`) |
| VT_DUTY | 22 | `0x16CF` | u16 � 0.0030518 % | 0 | 200 |  Source `g_fCC_Switch_FilteredSignal` (`0xFFFF8280`). Le nom Ghidra ne correspond pas au DID (rapport cyclique de l'OCV VCT) =� |
| PID_1724 | 22 | `0x1724` | A � 0.13725 (= 35/255) | 0 | 35 |  `g_fVCT_ActualPos_B` (`0xFFFF8284`). Seconde mesure de position VCT, unit� probable � =� |
| PID_1708 | 22 | `0x1708` | bit 0x40 | 0 | 1 |  `g_bVCT_Mode` (`0xFFFF82A5`) = en r�alit� r�duction de couple DSC active (voir [FUELSYS_STATUS_LFH9EE.md](FUELSYS_STATUS_LFH9EE.md) �5.2) |
| ETC_DSD_DEG | 22 | `0x091A` | u16 � 1/512 � | 0 | 128 |  Angle papillon demand� `g_wETC_DSD_Angle_Deg` (`0xFFFF54C0`, float) |
| ETC_ACT_DEG | 22 | `0x093C` | u16 � 1/512 � | 0 | 128 |  Angle papillon r�el `g_wETC_ACT_Angle_Deg` (`0xFFFF66E8`, float) |
| APP | 22 | `0x1340` | A � 100/255 % | 0 | 100 |  Source `g_wTP2_Scaled` (`0xFFFF56C8`, float en %) |
| IDLE | 22 | `0x096E` | u16 � 0.25 tr/min | 0 | 16383 |  Consigne de ralenti `g_fIdle_Speed_Target` (`0xFFFF7130`) |
| EGRP_STEPS | 22 | `0x098E` | u16 pas | 0 | 255 |  Position du moteur pas-�-pas EGR `g_wEGRP_Steps` (`0xFFFF7EE8`, u8) |
| IMTV_SW | 22 | `0x160D` | bit 0x02 | 0 | 1 |  Volet d'admission variable `g_bIMTV_Switch_Status` (`0xFFFF9FD8`) |

### 2.6 Charge �lectrique, chauffages, ventilateurs

| Nom | Mode | DID | Scaling | Min | Max | Description |
|---|---|---|---|---|---|---|
| GEN_V | 22 | `0x16E9` | u16 � 0.125 V | 0 | 8191 |  Tension alternateur `g_wGenerator_Output_Voltage` (`0xFFFF6798`, float) |
| GEN_DSD_V | 22 | `0x097C` | u16 � 1/2048 V | 0 | 32 |  Tension alternateur demand�e `g_wGEN_DSD_Voltage` (`0xFFFF67C0`, float) |
| GEN_FC | 22 | `0x16E8` | u16 � 0.0030518 % | 0 | 200 |  Rapport cyclique du champ alternateur `g_wGenerator_FieldCoil_Duty` (`0xFFFF6810`, float) |
| GEN_CHRGLP | 22 | `0x0968` | octet 0 bit 0x01 ; octet 1 = 0 | 0 | 1 |  T�moin de charge `g_bGEN_ChargeLight` (`0xFFFF68FE`) |
| O2S_HTR11_SW / O2S_HTR12_SW | 22 | `0x1631` | bit 0x01 / bit 0x02 | 0 | 1 |  Chauffage sonde amont actif si `g_bO2Heater_Control_Flags` (`0xFFFF9F90`, float) > 0 ; sonde aval si `g_bO2S2_Heater_Control` (`0xFFFFA11C`) > 0 |
| FAN3_SW | 22 | `0x0967` | octet 0 = 0 ; octet 1 bit 0x04 | 0 | 1 |  `g_bFAN3_Switch_Status` (`0xFFFF9FE6`) |
| FAN1/FAN2/IMRC/MIL_SW | 22 | `0x1103` | bits 0x20 / 0x10 / 0x08 / 0x04 |  |  |  0x20 = `RAM_g_bDID1103_Bit20_SrcA` (`0xFFFF82C6`) ou `RAM_g_bDID1103_Bit20_SrcB` (`0xFFFF82C5`) ; 0x10 = `RAM_g_bDID1103_Bit10_Src` (`0xFFFF8194`) ; 0x08 = `RAM_g_bDID1103_Bit08_Src` (`0xFFFF9FE5`) ; 0x04 = `RAM_g_bDID1103_Bit04_Src` (`0xFFFF9FE4`). Correspondance bit � nom communautaire =� |

### 2.7 Contacteurs

| Nom | Mode | DID | Scaling | Min | Max | Description |
|---|---|---|---|---|---|---|
| ACCS/BOO/INGEAR/PSP_SW | 22 | `0x1101` | bits |  |  |  0x80 = clim `g_bSwitch_ACCS` (`0xFFFF7104`) ; 0x08 = frein `g_bSwitch_BOO` (`0xFFFF6FBA`) ; 0x02 = direction assist�e `g_bSwitch_PSP` (`0xFFFF70EE`) ; 0x01 = rapport engag� `g_bSwitch_InGear` (`0xFFFF70F7`) |
| PID_1102 | 22 | `0x1102` | bit 0x01 | 0 | 1 |  `RAM_g_bSwitch_DID1102` (`0xFFFF70F4`), r�le =� |
| AC_REQ_SW | 22 | `0x1104` | bit 0x01 | 0 | 1 |  Demande de clim `RAM_g_bAC_Request` (`0xFFFF6784`) |
| CPP/BPA/PNP/IVS_SW | 22 | `0xA211` | 2 octets de bits |  |  |  Octet 1 : 0x10 si `g_bIAT_DeltaPrev_Flag` (`0xFFFF722A`) = 0 ; 0x04 = `RAM_g_bDIDA211_Bit04_Src` (`0xFFFF7106`). Octet 2 : 0x01 = `g_bLaunchControl_Enable` (`0xFFFF7100`) ; 0x02 si `RAM_g_bDIDA211_B2Bit02_SrcInv` (`0xFFFF70F1`) = 0. Correspondance avec CPP/BPA/PNP/IVS =� |
| PID_1681_DISABLED | 22 | `0x1681` | bit 0x40 | 0 | 1 |  `RAM_g_bDID1681_Bit40_Src` (`0xFFFF6FA8`), r�le =� |

### 2.8 V�hicule, CAN

| Nom | Mode | DID | Scaling | Min | Max | Description |
|---|---|---|---|---|---|---|
| TIRESIZE | 22 | `0x16F0` | u16 tours/mile | 0 | 65535 |  `g_wTireRevPerMile` (`0xFFFF9224`) ; 807 pour du 225/45R17 |
| PID_171E | 22 | `0x171E` | A brut | 0 | 255 |  `g_bCAN_TxFlexFuel_Byte2` (`0xFFFF8C4E`) |
| PID_171F | 22 | `0x171F` | A brut | 0 | 255 |  `g_bCAN_TxFlexFuel_Byte3` (`0xFFFF8C4F`) |
| PID_1721 | 22 | `0x1721` | u16 � 1 | 0 | 65535 |  `g_bCAN_TxFrame2_Byte0` (`0xFFFF885C`, float). R�le =� |
| PID_1722 | 22 | `0x1722` | u16 � 1 | 0 | 65535 |  `g_bCAN_TxFrame2_Byte4` (`0xFFFF8860`, float). R�le =� |
| PID_17A6 | 22 | `0x17A6` | A brut | 0 | 255 |  `RAM_g_u8DID17A6_Src` (`0xFFFF82CC`), r�le =� |

### 2.9 Instantan� m�moris� `0x1710` (7 octets)

| Nom | Mode | DID | Scaling | Min | Max | Description |
|---|---|---|---|---|---|---|
| PID_1710 octet 0 | 22 | `0x1710` | A | 0 | 255 |  `RAM_g_fNVM_DID1710_B0` (`0xFFFF2808`) |
| PID_1710 octet 1 | 22 | `0x1710` | A  40 �C | 40 | 215 |  `RAM_g_fNVM_DID1710_B1_degC` (`0xFFFF2810`) : une temp�rature |
| PID_1710 octets 2 et 3 | 22 | `0x1710` | A � 0.1953  25 | 25 | 24.8 |  `RAM_g_fNVM_DID1710_B2` (`0xFFFF2818`) et `RAM_g_fNVM_DID1710_B3` (`0xFFFF2820`). Format typique d'un trim en % =� |
| PID_1710 octet 4 | 22 | `0x1710` | bits 0x01&0x20 |  |  |  `RAM_g_bNVM_DID1710_B4_Bit01` (`0xFFFF282C`) � `RAM_g_bNVM_DID1710_B4_Bit20` (`0xFFFF2836`), un indicateur tous les 2 octets |
| PID_1710 octet 5 | 22 | `0x1710` | A | 0 | 255 |  `RAM_g_u8NVM_DID1710_B5` (`0xFFFF2828`) ; bit 0x02 effac� si `RAM_g_bDID1710_B5_FullMask` (`0xFFFF922C`) ` 1 |
| PID_1710 octet 6 | 22 | `0x1710` | A | 0 | 255 |  `RAM_g_u8NVM_DID1710_B6` (`0xFFFF282A`) |

Toutes ces valeurs sont lues en m�moire sauvegard�e avec v�rification (`ReadVerify_Locked_u32` (`0x0001B758`), `ReadVerify_Locked_u8_Complement` (`0x0001B672`)). Il s'agit probablement d'un instantan� conserv� � l'arr�t =�.

### 2.10 Compteurs et mots m�moris�s `0xC900``0xC913`

| Nom | Mode | DID | Scaling | Min | Max | Description |
|---|---|---|---|---|---|---|
| PID_C900 / C901 | 22 | `0xC900` / `0xC901` | u16 (mot haut / mot bas) | 0 | 65535 |  `RAM_g_dwNVM_DIDC900` (`0xFFFF27B8`), u32 lu par `ReadVerify_Locked_u32_Int` (`0x0001B6F2`) |
| PID_C902 / C903 | 22 | `0xC902` / `0xC903` | idem | 0 | 65535 |  `RAM_g_dwNVM_DIDC902` (`0xFFFF27C0`) |
| PID_C904 / C905 | 22 | `0xC904` / `0xC905` | idem | 0 | 65535 |  `RAM_g_dwNVM_DIDC904` (`0xFFFF27C8`) |
| PID_C906 / C907 | 22 | `0xC906` / `0xC907` | idem | 0 | 65535 |  `RAM_g_dwNVM_DIDC906` (`0xFFFF27D0`) |
| PID_C908 / C909 | 22 | `0xC908` / `0xC909` | idem | 0 | 65535 |  `RAM_g_dwNVM_DIDC908` (`0xFFFF27D8`) |
| PID_C90A & C90D | 22 | `0xC90A``0xC90D` | u16 brut | 0 | 65535 |  `RAM_g_wDIDC90A_Src` (`0xFFFF906C`) � `RAM_g_wDIDC90D_Src` (`0xFFFF9072`) |
| PID_C90E / C90F | 22 | `0xC90E` / `0xC90F` | u16 (haut / bas) | 0 | 65535 |  `RAM_g_dwNVM_DIDC90E` (`0xFFFF27E8`) |
| PID_C912 / C913 | 22 | `0xC912` / `0xC913` | u16 (haut / bas) | 0 | 65535 |  `RAM_g_dwNVM_DIDC912` (`0xFFFF27F0`) |

R�le exact non identifi� (compteurs d'usage ou de diagnostic probables =�).

### 2.11 Identification calculateur

| Nom | Mode | DID | Scaling | Min | Max | Description |
|---|---|---|---|---|---|---|
| PID_E611 | 22 | `0xE611` | 24 octets ASCII |  |  |  Cha�ne ROM `0x000B8043` : `SW-LFH9EE000.HEX` + 8 octets nuls |
| PID_E21B | 22 | `0xE21B` | 4 octets ASCII |  |  |  ROM `0x000B8046``0x000B8049` : `LFH9` |
| PID_E21C | 22 | `0xE21C` | 4 octets constants |  |  |  `31 38 00 00` (� 18 �) |
| PID_E21D | 22 | `0xE21D` | 4 octets constants |  |  |  `38 38 31 00` (� 881 �) |
| PID_E21E | 22 | `0xE21E` | 4 octets |  |  |  Octet ROM `0x000B804B` (`E`), remplac� par un espace s'il vaut `0`, puis `00 00 00` |
| PID_E6F2 / E6F3 | 22 | `0xE6F2` / `0xE6F3` | A constant | 0xF0 | 0xF0 |  Constante 0xF0 |
| PID_FF40 | 22 | `0xFF40` | 2 octets ASCII |  |  |  ROM `0x000B805B` : `06` |
| PID_FF41 | 22 | `0xFF41` | 4 octets ASCII |  |  |  ROM `0x000B805D` : `000 ` |
| PID_FF42 | 22 | `0xFF42` | 3 octets |  |  |  ROM `0x00000FF8``0x00000FFA` = `27 97 20` |
| PID_FF43 | 22 | `0xFF43` | 3 octets |  |  |  ROM `0x00000FFB``0x00000FFD` = `40 71 71` |

### 2.12 Session, s�curit�, divers diagnostics

| Nom | Mode | DID | Scaling | Min | Max | Description |
|---|---|---|---|---|---|---|
| PID_C115 | 22 | `0xC115` | A | 0 | 255 |  `RAM_g_u8Diag_DIDC115` (`0xFFFFA02D`), �tat de session diagnostic =� |
| PID_C116 | 22 | `0xC116` | 4 octets |  |  |  Saut direct vers `OBD_Session_Timeout_Manager` (`0x00091BA0`) |
| PID_C117 | 22 | `0xC117` | 4 octets |  |  |  `RAM_g_u8Diag_DIDC117_B1` (`0xFFFFA02E`), `RAM_g_u8Diag_DIDC117_B2` (`0xFFFFA02F`), puis 0 |
| PID_C124 | 22 | `0xC124` | A | 0 | 255 |  `OBD_DIDC124_Get` (`0x00091D92`) |
| PID_D100 | 22 | `0xD100` | A | 0 | 255 |  `OBD_DIDD100_Get` (`0x0007DCF4`) |
| PID_FF10 | 22 | `0xFF10` | 4 octets de bits |  |  |  Octet 1 : 0x40 `RAM_g_bDiag_DIDFF10_Bit40` (`0xFFFFA034`), 0x20 `RAM_g_bDiag_DIDFF10_Bit20` (`0xFFFFA033`), 0x08 `RAM_g_bDiag_DIDFF10_Bit08` (`0xFFFFA032`), 0x04 `RAM_g_bDiag_DIDFF10_Bit04` (`0xFFFFA031`), plus des bits de registres d'�tat |
| PID_FF11 | 22 | `0xFF11` | 4 octets de bits |  |  |  Drapeaux `RAM_g_DiagFlags_DIDFF11_A` (`0xFFFF9264`) et `RAM_g_DiagFlags_DIDFF11_B` (`0xFFFF9260`) |
| PID_FF30 | 22 | `0xFF30` | s16 � 0.0625 | 2048 | 2047.9 |  `RAM_g_fDIDFF30_Src` (`0xFFFF4F28`), r�le =� |
| PID_FF33 | 22 | `0xFF33` | A | 0 | 255 |  `RAM_g_fDIDFF33_Src` (`0xFFFF51B4`), r�le =� |
| PID_FF24 / FF29 / FF34 | 22 | `0xFF24` / `0xFF29` / `0xFF34` | constante | 0 | 0 |  Renvoient toujours 0 |
| PID_FF50 / FF51 | 22 | `0xFF50` / `0xFF51` | u16 brut | 0 | 65535 |  `RAM_g_wWriteDID_FF50` (`0xFFFF92B0`) et `RAM_g_wWriteDID_FF51` (`0xFFFF92B2`), �crits par le service 0x2E (�criture de DID) |
| PID_FF60 | 22 | `0xFF60` | A | 0 | 255 |  `RAM_g_u8Diag_DIDFF60` (`0xFFFFA035`) |

### 2.13 DID de la liste communautaire absents de cette ROM 

`0x09D3`, `0x172E`, `0x1730`, `0x1735`, `0x1736`, `0x1737`, `0x173B` ne figurent pas dans la table. L'ECU r�pond `7F 22 31`.

---

## 3. Mode 23  adresses RAM � journaliser

Avec le service `0x23` (ReadMemoryByAddress), n'importe quelle adresse RAM peut �tre lue. Seules les variables identifi�es et utiles pour la mise au point sont list�es.

R�gles de lecture :
- pr�fixe `f` = float32 IEEE 754 big-endian (4 octets), valeur directement en unit� physique ;
- pr�fixe `w` = u16 (2 octets) ; `b` / `u8` = 1 octet (indicateur 0/1 ou entier) ; `dw` = u32 ;
- � plusieurs noms Ghidra commen�ant par `g_w` d�signent en r�alit� des float : la colonne Scaling donne le vrai format ;
- Min/Max = plage physique typique, pas une borne cod�e.

### 3.1 R�gime, vitesse

| Nom | Mode | Adresse | Scaling | Min | Max | Description |
|---|---|---|---|---|---|---|
| `g_fRPM_Filtered` | 23 | `0xFFFF6D5C` | float, tr/min | 0 | 8000 | R�gime filtr� (PID 0x0C) |
| `RAM_g_fRPM_DFCO_Predicted` | 23 | `0xFFFF6D64` | float, tr/min | 0 | 8000 | R�gime anticip� utilis� par la coupure en d�c�l�ration |
| `RAM_g_fVSS_Selected_kmh` | 23 | `0xFFFF6D04` | float, km/h | 0 | 255 | Vitesse retenue (PID 0x0D) |
| `g_fVSS_kmh` | 23 | `0xFFFF6D00` | float, km/h | 0 | 255 | Vitesse v�hicule |
| `g_fVSS_Misc_6A8A` / `g_fVSS_Misc_6A8C` | 23 | `0xFFFF6A8A` / `0xFFFF6A8C` | u16 brut CAN | 0 | 65535 | Vitesses roues AR gauche / AR droite issues de la trame CAN 0x4B0 |

### 3.2 Temp�ratures, pression atmosph�rique

| Nom | Mode | Adresse | Scaling | Min | Max | Description |
|---|---|---|---|---|---|---|
| `g_fECT_degC` | 23 | `0xFFFF6CC8` | float, �C | 40 | 130 | Temp�rature moteur utilis�e par les calculs |
| `RAM_g_fECT_Reported_degC` | 23 | `0xFFFF4CD4` | float, �C | 40 | 130 | ECT publi�e (PID 0x05, CAN 0x240) |
| `g_fIAT_degC` | 23 | `0xFFFF6CE8` | float, �C | 40 | 100 | Temp�rature d'air |
| `RAM_g_fIAT_Reported_degC` | 23 | `0xFFFF4CC4` | float, �C | 40 | 100 | IAT publi�e (PID 0x0F) |
| `RAM_g_fAmbientAirTemp_degC` | 23 | `0xFFFF8FF8` | float, �C | 40 | 60 | Temp�rature ext�rieure (PID 0x46) |
| `RAM_g_fCatTemp_B1S1_degC` | 23 | `0xFFFF777C` | float, �C | 0 | 1000 | Temp�rature catalyseur mod�lis�e (PID 0x3C) |
| `RAM_g_fBaro_kPa` | 23 | `0xFFFF4F64` | float, kPa | 60 | 105 | Pression atmosph�rique (PID 0x33) |

### 3.3 Air, charge, load scaling

D�tails : [LOAD_SCALING.md](LOAD_SCALING.md) et [LOAD_MANAGEMENT_LFH9EE.md](LOAD_MANAGEMENT_LFH9EE.md).

| Nom | Mode | Adresse | Scaling | Min | Max | Description |
|---|---|---|---|---|---|---|
| `g_fMAP_Pressure_kPa` | 23 | `0xFFFF50CC` | float, kPa | 15 | 105 | Pression collecteur |
| `g_fLoad_FromMAF` | 23 | `0xFFFF6E78` | float, g/s | 0 | 250 | D�bit d'air MAF (PID 0x10) |
| `g_fMAF_Voltage` | 23 | `0xFFFF6E40` | float, V | 0 | 5 | Tension MAF mise � l'�chelle |
| `g_fLoad_Normalized` | 23 | `0xFFFF6EC8` | float, ratio | 0 | 1.3 | Charge normalis�e (1.0 = 100 %, PID 0x43) |
| `g_fLoad_Limit` | 23 | `0xFFFF6E60` | float, ratio | 0 | 2 | Limite de charge |
| `g_fLoad_Factor2` | 23 | `0xFFFF6ECC` | float, ratio | 0.6 | 1.2 | Facteur densit� baro/temp�rature |
| `g_fLoad_Relative` | 23 | `0xFFFF6F88` | float, ratio | 0 | 1.3 | Charge relative |
| `g_fLoad_Target` | 23 | `0xFFFF6EE0` | float, ratio | 0 | 1.3 | Charge cible |
| `g_fLoad_MethodSelected` | 23 | `0xFFFF6E68` | float |  |  | M�thode de calcul de charge retenue |
| `g_fRawLoad_SD` | 23 | `0xFFFF6E58` | float, ratio | 0 | 1.5 | Charge brute speed-density |
| `RAM_g_fLoadFinal_SD` | 23 | `0xFFFF6E44` | float, ratio | 0 | 1.5 | Charge speed-density finale |
| `g_fLoadScale_SD` | 23 | `0xFFFF6E48` | float | 0 | 2 | Facteur d'�chelle speed-density |
| `g_fVE_TableResult_SD` | 23 | `0xFFFF6E50` | float | 0 | 1.5 | Sortie de la table VE |
| `RAM_g_fVCT_Comp_SD` | 23 | `0xFFFF6E54` | float |  |  | Compensation VCT de la charge |
| `g_fRawLoad_VCT` | 23 | `0xFFFF6EFC` | float, ratio | 0 | 1.5 | Charge brute branche VCT |
| `g_fLoadFinal_VCT` | 23 | `0xFFFF6EE8` | float, ratio | 0 | 1.5 | Charge finale branche VCT |
| `g_fLoadBlend_VCT` | 23 | `0xFFFF6F8C` | float | 0 | 1 | M�lange des branches VCT |
| `g_fRawLoad_AlphaN` | 23 | `0xFFFF6F18` | float, ratio | 0 | 1.5 | Charge brute alpha-N |

### 3.4 Carburant, trims, DFCO

| Nom | Mode | Adresse | Scaling | Min | Max | Description |
|---|---|---|---|---|---|---|
| `g_fIPW_Computed` | 23 | `0xFFFF7484` | float, ms | 0 | 25 | Temps d'injection final |
| `RAM_g_fSTFT_pct` | 23 | `0xFFFF75E0` | float, % | 25 | +25 | Correction court terme (PID 0x06, ROM d'origine) |
| `RAM_g_fLTFT_pct` | 23 | `0xFFFF75F0` | float, % | 25 | +25 | Correction long terme (PID 0x07) |
| `g_fLTFT_Learned` | 23 | `0xFFFF794C` | float |  |  | Valeur LTFT apprise |
| `g_fSTFT_FIFO_Current` | 23 | `0xFFFF7880` | float, � | 0.7 | 1.3 | Lambda command� (PID 0x44) |
| `RAM_g_bFuelSys_ClosedLoopActive` | 23 | `0xFFFF75E8` | u8, 0/1 | 0 | 1 | Boucle ferm�e active |
| `RAM_g_u8FuelSys_Mode` | 23 | `0xFFFF7346` | u8, �num�r� |  |  | Mode du syst�me carburant (0x02, 0x10&) |
| `RAM_g_fDFCO_FuelMultiplier` | 23 | `0xFFFF7560` | float | 0 | 1 | Multiplicateur de coupure en d�c�l�ration (0 = coup�) |
| `g_fDFCO_ReinstMult` | 23 | `0xFFFF7568` | float | 0 | 1.5 | Multiplicateur de r�attelage apr�s DFCO |
| `RAM_g_fIPW_LoadTransientEnrichmentPct` | 23 | `0xFFFF75A8` | float, % | 0 | 50 | Enrichissement transitoire tip-in |
| `RAM_g_fIPW_AccessoryLoadEnrichmentPct` | 23 | `0xFFFF77B0` | float, % | 0 | 20 | Enrichissement li� aux accessoires |
| `RAM_g_fFuelLevel_Pct` | 23 | `0xFFFF8E44` | float, % | 0 | 100 | Niveau de carburant |

### 3.5 Lambda AFS

| Nom | Mode | Adresse | Scaling | Min | Max | Description |
|---|---|---|---|---|---|---|
| `RAM_g_fAFS_EqRatio_Instant` | 23 | `0xFFFF8830` | float, � | 0.6 | 1.6 | � instantan� (DID 0x174F) |
| `RAM_g_fAFS_EqRatio_Selected_DID174E` | 23 | `0xFFFF8848` | float, � | 0.6 | 1.6 | � s�lectionn� (DID 0x174E) |
| `RAM_g_fAFS_EqRatio_Reported` | 23 | `0xFFFF6E34` | float, � | 0.6 | 1.6 | � publi� (PID 0x34) |
| `RAM_g_fAFS_Current_Filtered_mA` | 23 | `0xFFFF582C` | float, mA | 5 | +5 | Courant de pompe AFS filtr� |
| `RAM_g_bAFS_EqRatio_AltSourceSel` | 23 | `0xFFFF8C54` | u8, 0/1 | 0 | 1 | Source lambda alternative forc�e |

### 3.6 Allumage, cliquetis

D�tails : [KNOCK_LFH9EE.md](KNOCK_LFH9EE.md).

| Nom | Mode | Adresse | Scaling | Min | Max | Description |
|---|---|---|---|---|---|---|
| `RAM_g_fSparkFinal_Published` | 23 | `0xFFFF7AA0` | float, � | 20 | 50 | Avance finale (PID 0x0E) |
| `RAM_g_fTorqueModel_SparkInput_deg` | 23 | `0xFFFF7AB0` | float, � | 20 | 50 | Avance utilis�e par le mod�le de couple |
| `RAM_g_fKR_Retard` | 23 | `0xFFFF7C20` | float, � | 0 | 15 | Retrait cliquetis courant |
| `RAM_g_fKR_Max` | 23 | `0xFFFF7C28` | float, � | 0 | 15 | Retrait maximal autoris� |
| `RAM_g_bHiDet_Mode` | 23 | `0xFFFF7C40` | u8, 0/1 | 0 | 1 | Mode haute d�tonation |
| `RAM_g_fHiDet_KRAccum` | 23 | `0xFFFF7C30` | float |  |  | Accumulateur de retrait pour HiDet |
| `RAM_g_fHiDet_AccumMinKR` | 23 | `0xFFFF7C4C` | float, � |  |  | Seuil minimal de retrait pour accumuler |
| `RAM_g_fKS_Mag` | 23 | `0xFFFF4E20` | float | 0 |  | Amplitude cliquetis mesur�e |
| `RAM_g_fKS_Threshold_Cur` | 23 | `0xFFFF4E58` | float | 0 |  | Seuil de d�tection courant |
| `RAM_g_fKS_Background_Cur` | 23 | `0xFFFF4E3C` | float | 0 |  | Bruit de fond |
| `RAM_g_fKS_MagGlobalEMA` | 23 | `0xFFFF4E38` | float | 0 |  | Moyenne glissante de l'amplitude |
| `RAM_g_u8KS_CylIndex` | 23 | `0xFFFF4E82` | u8 | 0 | 3 | Index du cylindre analys� |
| `RAM_g_bKS_KnockEvent` | 23 | `0xFFFF7E89` | u8, 0/1 | 0 | 1 | Cliquetis valid� |
| `RAM_g_fSparkTransient_RequestFinal` | 23 | `0xFFFF7984` | float, � |  |  | Retrait transitoire tip-in |
| `RAM_g_fSparkFromStop_RetardRequest` | 23 | `0xFFFF7DA0` | float, � |  |  | Retrait au d�part arr�t� |

### 3.7 Calage variable (VCT)

| Nom | Mode | Adresse | Scaling | Min | Max | Description |
|---|---|---|---|---|---|---|
| `RAM_g_fVCT_ActualAngle` | 23 | `0xFFFF81FC` | float, � | 5 | 50 | Calage r�el (DID 0x16CD) |
| `RAM_g_fVCT_DesiredAngle` | 23 | `0xFFFF8204` | float, � | 0 | 50 | Calage demand� |
| `RAM_g_fVCT_AngleError` | 23 | `0xFFFF8220` | float, � | 50 | 50 | �cart (DID 0x16CE) |
| `RAM_g_fVCT_TargetTable_Out` | 23 | `0xFFFF82A8` | float, � | 0 | 50 | Sortie de la table `VCT_Target` |
| `RAM_g_fVCT_TargetLoad_Filt` | 23 | `0xFFFF821C` | float, ratio | 0 | 1.3 | Charge filtr�e qui indexe `VCT_Target` |
| `RAM_g_bVCT_ControlActive` | 23 | `0xFFFF8293` | u8, 0/1 | 0 | 1 | R�gulation VCT active (ECT e 63 �C) |
| `RAM_g_bVCT_Fault` | 23 | `0xFFFF8292` | u8, 0/1 | 0 | 1 | D�faut VCT |
| `g_fCC_Switch_FilteredSignal` | 23 | `0xFFFF8280` | float, % | 0 | 100 | Rapport cyclique OCV (DID 0x16CF), nom Ghidra � revoir =� |
| `g_fVCT_ActualPos_B` | 23 | `0xFFFF8284` | float | 0 | 35 | Seconde mesure de position VCT (DID 0x1724) |

### 3.8 Papillon, p�dale, couple, DSC

D�tails : [TORQUE_MODEL_LFH9EE.md](TORQUE_MODEL_LFH9EE.md).

| Nom | Mode | Adresse | Scaling | Min | Max | Description |
|---|---|---|---|---|---|---|
| `g_fAPP_Pct` | 23 | `0xFFFF6CA4` | float, % | 0 | 100 | P�dale d'acc�l�rateur |
| `g_wTP2_Scaled` | 23 | `0xFFFF56C8` | float, % | 0 | 100 | Valeur du DID APP 0x1340 |
| `RAM_g_fCAN_ThrottleDemandPct` | 23 | `0xFFFF6C80` | float, % | 0 | 100 | Demande papillon |
| `g_wETC_DSD_Angle_Deg` | 23 | `0xFFFF54C0` | float, � | 0 | 90 | Angle papillon demand� |
| `g_wETC_ACT_Angle_Deg` | 23 | `0xFFFF66E8` | float, � | 0 | 90 | Angle papillon r�el |
| `RAM_g_fDBW_TPCommand` | 23 | `0xFFFF385C` | float | 0 | 100 | Consigne papillon finale |
| `RAM_g_fDBW_TPTarget_FromTorque` | 23 | `0xFFFF38F8` | float | 0 | 100 | Papillon d�duit de la consigne de couple |
| `RAM_g_fDBW_DriverTorqueReq_Nm` | 23 | `0xFFFF3858` | float, N�m | 0 | 250 | Couple demand� par le conducteur |
| `RAM_g_fDBW_FinalTorqueTarget` | 23 | `0xFFFF38F4` | float, N�m | 0 | 250 | Consigne de couple apr�s arbitrage |
| `RAM_g_fDBW_EstTorque_Arb_Nm` | 23 | `0xFFFF384C` | float, N�m | 0 | 250 | Couple estim� utilis� par l'arbitrage |
| `RAM_g_fDBW_FinalBMEP_kPa` | 23 | `0xFFFF3850` | float, kPa | 0 | 1500 | BMEP finale |
| `RAM_g_fTorqueModel_Est_Base_Nm` | 23 | `0xFFFF6FF4` | float, N�m | 0 | 250 | Couple estim� de base |
| `RAM_g_fTorqueModel_Ind_Base_Nm` | 23 | `0xFFFF706C` | float, N�m | 0 | 300 | Couple indiqu� de base |
| `RAM_g_fDSC_TorqueLimit` | 23 | `0xFFFF7024` | float, N�m | 0 | 250 | Limite de couple demand�e par le DSC |
| `RAM_g_fDSC_TorqueRequestA` | 23 | `0xFFFF6A3C` | float |  |  | Requ�te de couple DSC re�ue par CAN |
| `RAM_g_bDSC_TorqueReductionActive` | 23 | `0xFFFF7064` | u8, 0/1 | 0 | 1 | R�duction de couple DSC active |
| `g_bVCT_Mode` | 23 | `0xFFFF82A5` | u8, 0/1 | 0 | 1 | R�duction de couple DSC (malgr� son nom, voir �2.5) |

### 3.9 Ralenti, charge �lectrique

| Nom | Mode | Adresse | Scaling | Min | Max | Description |
|---|---|---|---|---|---|---|
| `g_fIdle_Speed_Target` | 23 | `0xFFFF7130` | float, tr/min | 600 | 1500 | Consigne de ralenti |
| `RAM_g_fBattery_Voltage` | 23 | `0xFFFF6C5C` | float, V | 9 | 16 | Tension batterie (PID 0x42) |
| `g_wGenerator_Output_Voltage` | 23 | `0xFFFF6798` | float, V | 12 | 15 | Tension alternateur |
| `g_wGEN_DSD_Voltage` | 23 | `0xFFFF67C0` | float, V | 12 | 15 | Tension alternateur demand�e |
| `g_wGenerator_FieldCoil_Duty` | 23 | `0xFFFF6810` | float, % | 0 | 100 | Rapport cyclique du champ |
| `g_bGEN_ChargeLight` | 23 | `0xFFFF68FE` | u8, 0/1 | 0 | 1 | T�moin de charge |
| `RAM_g_wEngine_RunTime_s` | 23 | `0xFFFF905C` | u16, s | 0 | 65535 | Temps depuis d�marrage |

### 3.10 Entr�es brutes A/N

| Nom | Mode | Adresse | Scaling | Min | Max | Description |
|---|---|---|---|---|---|---|
| `g_wMAF_Sensor_Voltage` | 23 | `0xFFFF710C` | u16 � 5/1024 V | 0 | 5 | MAF |
| `g_wMAP_Sensor_Voltage` | 23 | `0xFFFF7114` | u16 � 5/1024 V | 0 | 5 | MAP |
| `g_wTP1_Sensor_ADC` | 23 | `0xFFFF7118` | u16 � 5/1024 V | 0 | 5 | Papillon piste 1 |
| `g_wTP2_Sensor_ADC` | 23 | `0xFFFF711A` | u16 � 5/1024 V | 0 | 5 | Papillon piste 2 (pente invers�e) |
| `g_wAPP1_Sensor_Voltage` | 23 | `0xFFFF711C` | u16 � 5/1024 V | 0 | 5 | P�dale piste 1 |
| `g_wAPP2_Sensor_Voltage` | 23 | `0xFFFF711E` | u16 � 5/1024 V | 0 | 5 | P�dale piste 2 |
| `g_wBARO_Sensor_Voltage` | 23 | `0xFFFF4C8E` | u16 � 5/65536 V | 0 | 5 | Capteur baro |
| `RAM_g_wIAT_Sensor_ADC` | 23 | `0xFFFF4CAE` | u16 � 5/65536 V | 0 | 5 | Capteur IAT |
| `RAM_g_wECT_Sensor_ADC` | 23 | `0xFFFF4CAC` | u16 � 5/65536 V | 0 | 5 | Capteur ECT |
| `RAM_g_wSCCS_Sensor_ADC` | 23 | `0xFFFF4CA6` | u16 � 5/65536 V | 0 | 5 | Commodo r�gulateur |

### 3.11 Contacteurs et sorties

| Nom | Mode | Adresse | Scaling | Min | Max | Description |
|---|---|---|---|---|---|---|
| `g_bSwitch_BOO` | 23 | `0xFFFF6FBA` | u8, 0/1 | 0 | 1 | Frein |
| `RAM_g_bSwitch_CPP` | 23 | `0xFFFF6FCC` | u8, 0/1 | 0 | 1 | Embrayage |
| `g_bSwitch_PSP` | 23 | `0xFFFF70EE` | u8, 0/1 | 0 | 1 | Pression de direction assist�e |
| `g_bSwitch_InGear` | 23 | `0xFFFF70F7` | u8, 0/1 | 0 | 1 | Rapport engag� |
| `g_bSwitch_ACCS` | 23 | `0xFFFF7104` | u8, 0/1 | 0 | 1 | Contacteur de clim |
| `RAM_g_bAC_Request` | 23 | `0xFFFF6784` | u8, 0/1 | 0 | 1 | Demande de clim |
| `RAM_g_bFuelPump_Relay` | 23 | `0xFFFF7F2C` | u8, 0/1 | 0 | 1 | Relais de pompe |
| `g_bLaunchControl_Enable` | 23 | `0xFFFF7100` | u8, 0/1 | 0 | 1 | Bit 0x01 de l'octet 2 du DID 0xA211 |
| `g_bIMTV_Switch_Status` | 23 | `0xFFFF9FD8` | u8, 0/1 | 0 | 1 | Volet d'admission variable |
| `g_bFAN3_Switch_Status` | 23 | `0xFFFF9FE6` | u8, 0/1 | 0 | 1 | Ventilateur 3 |
| `g_wEGRP_Steps` | 23 | `0xFFFF7EE8` | u8, pas | 0 | 255 | Position EGR |

> Les tampons de trames CAN, les �tats d'alimentation et les compteurs internes sont list�s dans [CAN_BUS_LFH9EE.md](CAN_BUS_LFH9EE.md) et [FUELSYS_STATUS_LFH9EE.md](FUELSYS_STATUS_LFH9EE.md).

---

## 4. Points � v�rifier

1. **PID 01 0x06 (STFT)** : la ROM de test renvoie la correction totale STFT+LTFT et non le STFT seul. Le code des deux ROM diff�re � `0x00077DA4`.
2. **Tensions mode 22** : les valeurs mesur�es sur la voiture doivent confirmer les formules /1024 V et �5/65536 V. Elles diff�rent du �0.001 V de la liste communautaire.
3. Correspondance des bits de `0x1103`, `0xA211` et `0x1706` (bit 0x80) avec les noms communautaires.
4. Nom Ghidra de `0xFFFF8280` (lu par VT_DUTY) et de `0xFFFF7880` (lu par le PID 0x44).
5. R�le des DID `0x1102`, `0x1681`, `0x1710`, `0x17A6`, `0x1721`, `0x1722`, `0xC9xx`, `0xFFxx`.
 