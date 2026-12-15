# BLE Reader Communication Protocol — Initial Proposal

## 1. Overview

Draft for how the **CORA® Reader** should sync data and pull calibration updates from the **CORA® Cloud Backend**. The **Mobile App** acts strictly as an untrusted store-and-forward relay: it talks to the Reader over BLE and forwards packets to the Cloud over HTTPS/mTLS.

### Framing & Security (AES-128-GCM)
To let the mobile app handle BLE transfers without letting it read or alter medical data, every message is split into a plaintext header and an encrypted payload:

- **`header_bytes` (Plaintext / AAD):** Raw CBOR-encoded bytes of the `header` map. The app can read this to handle chunking, progress UI, deduplication, and retries. It gets passed verbatim as AES-128-GCM Associated Data (AAD), so any tampering breaks decryption on the receiving end.
- **`nonce` (`bstr(12)`):** Unique 96-bit IV per message. Keys are derived per direction using HKDF-SHA256 from the device key `K_dev`: `K_up` (Reader → Cloud) and `K_down` (Cloud → Reader).
- **`ciphertext` (`bstr`):** CBOR-encoded `payload` map, encrypted by the sender.
- **`tag` (`bstr(16)`):** 128-bit GCM authentication tag covering both `ciphertext` and `header_bytes`.

### BLE Chunking
Since an AEAD envelope won't likely fit in a single BLE notification, it's splitted into chunks and prepend a 7-byte header to each:

| Offset | Field | Type | Notes |
| :--- | :--- | :--- | :--- |
| `0` | `xfer_id` | `uint8` | Rolling transfer ID (`0..255`). |
| `1..2` | `chunk_idx` | `uint16` (LE) | Zero-based chunk index (`0 .. total_chunks - 1`). |
| `3..4` | `total_chunks` | `uint16` (LE) | Total chunks in this envelope. |
| `5..6` | `total_len` | `uint16` (LE) | Total byte length once reassembled. |
| `7..N` | `chunk_data` | `bytes` | Slice of the serialized AEAD envelope. |

---

## 2. Message 1: `sync_data` (`msg_type = 1`, Reader → Cloud)

Used to upload stored implant measurements, RF telemetry, and basic Reader health info. Records are sent in micro-batches. Connection-level info only goes in the `session` block on the first batch (`batch_seq == 0`) so it isn't repeated on every packet.

### `header` (Plaintext AAD)

| Field | Type | Example | Notes |
| :--- | :--- | :--- | :--- |
| `v` | `uint8` | `1` | Protocol version, so the Cloud can support multiple firmware schemas later. |
| `msg_type` | `uint8` | `1` | `1 = sync_data`. |
| `msg_id` | `uint32` | `8821` | Monotonic ID per uplink packet. Echoed in `sync_response.to_msg_id` to match ACKs. |
| `reader_uid` | `bstr(8)` | `h'A9560992D3242000'` | Reader hardware serial/UID for KMS key lookup and logs. Kept out of open BLE advertising packets. |
| `session_id` | `uint32` | `412` | Groups all batches from a single BLE export so retries or out-of-order uploads don't get mixed up. |
| `batch_seq` | `uint16` | `0` | Zero-based batch index within `session_id`. `0` means `payload.session` is included. |
| `is_last` | `bool` | `false` | `true` on the last batch of the session. |
| `rec_count` | `uint16` | `3` | Exact number of items in `payload.records[]` (useful if there are gaps in `range`). |
| `range` | `[uint32, uint32]` | `[1042, 1044]` | Inclusive `[min_id, max_id]` of the records in this batch. |

### `payload.session` (Encrypted — `batch_seq == 0` only)

| Field | Type | Example | Notes |
| :--- | :--- | :--- | :--- |
| `fw` | `tstr` | `"1.1.1"` | Reader firmware version. |
| `bat_mv` | `uint16` | `3850` | Battery voltage (mV) read at the start of the BLE connection. |
| `active_cals` | `object[]` | `[{"sensor_uid": h'FF0F355810', "cal_crc": h'A77055D1', "cal_ver": 1}]` | Calibrations currently loaded on the Reader. Cloud checks these and sends updates in `sync_response` if anything is outdated or mismatched. |
| `reader_errs` | `uint8[]` | `[]` | Active fault codes (`[]` means healthy). |

### `payload.records[]` (Encrypted — per measurement)

| Field | Type | Example | Notes |
| :--- | :--- | :--- | :--- |
| `id` | `uint32` | `1042` | Flash storage index, used for deduplication and knowing what's safe to erase. |
| `sensor_uid` | `bstr(5)` | `h'FF0F355810'` | UID coming from the implant. |
| `ts_ms` | `uint64` | `1793869778213` | UTC timestamp. |
| `ts_ok` | `bool` | `true` | `true` if RTC is valid, `false` if `RTC_UNSYNCED`. |
| `st` | `uint8` (Enum) | `0` | Status code (`0 = OK`, `1 = CRC_ERROR`, `2 = NO_FRAME`, `3 = PARTIAL_BURST`, `4 = NO_CAL`). |
| `ok_n` | `uint16` | `22` | Number of valid RF frames decoded and averaged from the burst. |
| `dt_ms` | `uint16` | `982` | Time (ms) spent acquiring those `ok_n` samples. *(Omitted if `ok_n == 0`.)* |
| `p_raw` | `uint32` | `6544482` | Mean raw pressure count across `ok_n` samples. *(Omitted if `ok_n == 0`.)* |
| `p_var` | `float32` | `14.0` | Variance across `ok_n` pressure samples. *(Omitted if `ok_n == 0`.)* |
| `t_raw` | `uint32` | `37636` | Mean raw temperature count across `ok_n` samples. *(Omitted if `ok_n == 0`.)* |
| `t_var` | `float32` | `2.0` | Variance across `ok_n` temperature samples. *(Omitted if `ok_n == 0`.)* |
| `amb_p_pa` | `float32` | `102322.03` | Ambient barometric pressure taken at measurement time. |
| `amb_t_c` | `float32` | `24.7` | Ambient temperature taken at measurement time. |
| `cal_crc` | `bstr(4)` | `h'A77055D1'` | CRC32 of the calibration file used for `iop`. *(Omitted if `ok_n == 0` or `st == 4`.)* |
| `cal_ver` | `uint32` | `1` | Version of the calibration file used for `iop`. *(Omitted if `ok_n == 0` or `st == 4`.)* |
| `rf_pct` | `float32` | `92.5` | RF coupling/power %. |
| `pll_v` | `float32` | `1.8253` | VCO control voltage on the RF front-end for frequency-lock debugging. |
| `iop` | `float32` | `13.6` | Final compensated intraocular pressure calculated on the Reader. *(Omitted if `ok_n == 0` or `st == 4`.)* |

---

## 3. Message 2: `cal_request` (`msg_type = 2`, Reader → Cloud)

Sent when the Reader sees a new or unknown `sensor_uid` with no local calibration file, or if the stored file fails its CRC check.

### `header` (Plaintext AAD)

| Field | Type | Example | Notes |
| :--- | :--- | :--- | :--- |
| `v` | `uint8` | `1` | Protocol version. |
| `msg_type` | `uint8` | `2` | `2 = cal_request`. |
| `msg_id` | `uint32` | `8822` | Matched against `sync_response.to_msg_id`. |
| `reader_uid` | `bstr(8)` | `h'A9560992D3242000'` | Reader UID. |

### `payload` (Encrypted)

| Field | Type | Example | Notes |
| :--- | :--- | :--- | :--- |
| `sensor_uid` | `bstr(5)` | `h'FF0F355810'` | Implant sensor UID we need calibration for. |
| `current_cal_crc` | `bstr(4) / null` | `null` | Current calibration CRC, or `null` if missing/corrupt. |
| `current_cal_ver` | `uint32 / null` | `null` | Current calibration version, or `null` if missing/corrupt. |

---

## 4. Message 3: `sync_response` (`msg_type = 3`, Cloud → Reader)

The Cloud's reply, encrypted and authenticated with `K_down`. The Reader should only accept `ack_ranges` if `to_msg_id` matches an uplink `msg_id` it's actively waiting on.

### `header` (Plaintext AAD)

| Field | Type | Example | Notes |
| :--- | :--- | :--- | :--- |
| `v` | `uint8` | `1` | Protocol version. |
| `msg_type` | `uint8` | `3` | `3 = sync_response`. |
| `to_msg_id` | `uint32` | `8821` | `msg_id` of the `sync_data` or `cal_request` this responds to. |
| `reader_uid` | `bstr(8)` | `h'A9560992D3242000'` | Target Reader UID so the mobile app routes it to the right device. |

### `payload` (Encrypted)

| Field | Type | Example | Notes |
| :--- | :--- | :--- | :--- |
| `status` | `uint8` (Enum) | `0` | `0 = OK`, `1 = CAL_NOT_FOUND`, `2 = PARSE_ERR`, `3 = RETRY`, `4 = UNKNOWN_READER`. |
| `srv_ts_ms` | `uint64` | `1795003200000` | Server UTC time so the Reader can fix RTC drift and clear `RTC_UNSYNCED`. |
| `ack_ranges` | `[uint32, uint32][]` | `[[1042, 1044]]` | Contiguous `[start_id, end_id]` ranges safely stored in the Cloud DB. Reader can mark these as reclaimable. |
| `cal` | `object / null` | `{ ... }` | Calibration payload, sent only for `cal_request` or when `active_cals` is out of sync; `null` otherwise. |

### `payload.cal` (`Mesograph2.0` Reference)

For rollback protection, the Reader should drop any update where `cal.cal_ver <= stored_cal_ver` for the same `sensor_uid`.

| Field | Type | Example | Notes |
| :--- | :--- | :--- | :--- |
| `cal_ver` | `uint32` | `1` | Version incremented by the Cloud on each revision. |
| `hw` | `tstr` | `"Mesograph2.0"` | Calibration hardware ID. |
| `sensor_uid` | `bstr(5)` | `h'FF0F355810'` | Target implant UID . |
| `cal_date` | `tstr` | `"2000-01-01"` | Date string `YYYY-MM-DD`. |
| `hw_alt` | `tstr / null` | `"Mesograph2.0"` | Secondary station field. |
| `model` | `tstr` | `"mesotecSCS-20"` | Sensor model. |
| `model_alt` | `tstr / null` | `"mesotecSCS-20"` | Secondary model field. |
| `p_norm` | `float32[2][3]` | `[[0, 50000, 0], [0, 50000, 0]]` | Pressure normalization params (`UNIDRUCK`). |
| `p_poly` | `[uint8, uint8, float64][]` | `[[0, 0, -13732.99], ...]` | Pressure polynomial terms (`UNIDRUCK`), `[p_exp, t_exp, coeff]`. |
| `t_norm` | `float32[2][3]` | `[[0, 50000, 0], [0, 50000, 0]]` | Temperature normalization params (`UNITEMP`). |
| `t_poly` | `[uint8, uint8, float64][]` | `[[0, 0, 37.0], [0, 1, 0.0]]` | Temperature polynomial terms (`UNITEMP`), `[p_exp, t_exp, coeff]`. |
| `drift` | `float32[2]` | `[8.0, 40.0]` | Drift coefficients (`DRIFT`). |
| `crc` | `bstr(4)` | `h'A77055D1'` | CRC32. |

---

## 5. Enums Reference

### `msg_type`
- `1` — `SYNC_DATA`: Uplink telemetry batch (Reader → Cloud).
- `2` — `CAL_REQUEST`: Uplink calibration request (Reader → Cloud).
- `3` — `SYNC_RESPONSE`: Downlink ACK and/or calibration payload (Cloud → Reader).

### Measurement Status (`st`)
- `0` — `OK`: Full burst succeeded (`ok_n == target_samples`).
- `1` — `CRC_ERROR`: Got RF frames from the implant, but CRC failed.
- `2` — `NO_FRAME`: No RF response from the implant (`ok_n == 0`).
- `3` — `PARTIAL_BURST`: Burst finished with some dropped frames (`0 < ok_n < target_samples`).
- `4` — `NO_CAL`: Valid raw burst (`ok_n > 0`), but no calibration loaded for `sensor_uid`.

### Response Status (`status`)
- `0` — `OK`: Processed normally.
- `1` — `CAL_NOT_FOUND`: Unknown `sensor_uid`; no calibration on the Cloud.
- `2` — `PARSE_ERR`: Bad CBOR or schema mismatch inside the decrypted payload.
- `3` — `RETRY`: Temporary Cloud issue; keep the records and try again later.
- `4` — `UNKNOWN_READER`: `reader_uid` isn't recognized or has been revoked.

### Reader Fault Codes (`reader_errs`)
- `1` — `LOW_BATTERY`: Battery too low for reliable RF sweeps.
- `2` — `BARO_SENSOR_FAULT`: Ambient pressure/temperature sensor failed self-test.
- `3` — `FLASH_NEAR_FULL`: Internal storage e.g. >85% full.
