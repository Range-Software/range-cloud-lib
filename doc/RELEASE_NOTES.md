## Version 1.5.0

### Compatibility

- Action `submit-report` is renamed to `report-submit`, in line with `report-download`.
  `RHttpServer` still accepts requests to `/submit-report/`, but cloud servers older than
  1.3.0 know only the old name. The C++ names follow:
  - `RCloudAction::Action::ReportSubmit` and `RCloudToolAction::ReportSubmit`
  - `requestReportSubmit()` (was `requestSubmitReport()`) and
    `processReportSubmitResponse()`
- `RCloudClient::requestReportProcess()` is removed, because the cloud server no longer
  has the `process-report` process. Use `RCloudClient::requestReportSubmit()`

### Highlights

- **Report management** - list, download and remove reports stored on the cloud server
- **File audit** - history of who uploaded, downloaded, updated or removed which file
- **Certificate revocation** - the private server refuses revoked client certificates

### Improvements

#### Reports

- New actions `list-reports` and `report-download` (both POST) return reports stored on
  the cloud server:
  - new class `RReportInfo` holds a report ID, user, address, time of receipt and the
    `RReportRecord`
  - added `requestListReports()` and `requestReportDownload()` to `RCloudToolAction` and
    `RCloudClient`. Results are delivered by the `RCloudClient::reportListAvailable()`
    and `reportsAvailable()` signals
- New action `report-remove` (POST) removes reports by ID or by the same filter as
  `list-reports`. Added `RCloudToolAction::requestReportRemove()` /
  `processReportRemoveResponse()` and `RCloudClient::requestReportRemove()`. IDs of the
  removed reports are delivered by the `RCloudClient::reportsRemoved()` signal
- `RReportRecord` holds a report type - `User`, `Crash`, `Usage` or `Unknown`:
  - it is carried as `type` (`user`, `crash`, `usage`, `unknown`) in the report record and
    summary, and can be used in the report filter
  - reports without a type, or with one not known to this version, are `Unknown`
  - the type is stated by the sender, so it must not be taken for a proof of origin

#### File audit

- New action `file-audit` (POST) returns the history of file store operations:
  - optional `resource-id` and `resource-name` filter by file ID and user name. The body
    may hold a Json object with `from`, `to` (ISO 8601 date-time), `action` and `limit`
  - added `RCloudToolAction::requestFileAudit()` / `processFileAuditResponse()` and
    `RCloudClient::requestFileAudit()`. Results are delivered by the
    `RCloudClient::fileAuditAvailable()` signal

#### Certificate revocation

- New thread-safe class `RTlsRevocationList` holds the serial numbers of revoked
  certificates, read from an OpenSSL CA database (`index.txt`, as kept by Range CA):
  - the database is re-read whenever its modification time or size changes, so a
    revocation takes effect without waiting for a new CRL. If it cannot be read, the last
    loaded list stays in effect
  - serial numbers are compared in any form (`9a:b1:...`, `9AB1...`, with or without
    leading zeros)
- `RHttpServer::setRevocationList()` makes the private server answer requests made with a
  revoked client certificate with `403 Forbidden` ("Client certificate is revoked"). They
  are logged with the user and the certificate serial number

### Bug fixes

- `RHttpServer` answered requests for an unknown path, or with a wrong HTTP method, with
  "Not found" but status `200 OK`, so clients took it for a success. The status is now
  `404 Not Found`
- Corrected the description of the `RCloudClient::statisticsAvailable()` signal, which
  said "File was downloaded"

---

## Version 1.4.1

### Bug fixes

- Authentication tokens were written to the log in plain text. `RHttpServer`
  logged the full URL of every request on the public port at info level,
  including the `auth-token` query parameter; `RHttpClient` logged the request
  URL the same way, and `RHttpMessage::print()` / `RNetworkMessage::print()`
  (called by `RCloudToolAction` at debug level) logged the url query and the
  token. The token value is now replaced by `<hidden>` in all of them
- New static functions `RHttpMessage::hideAuthToken()` return a copy of a
  `QUrl` or `QUrlQuery` with the `auth-token` value hidden, for safe logging

## Version 1.4.0

### Improvements

- New class `RHttpAccessFilter` filters incoming connections by IP address. It
  holds a whitelist and a blacklist of addresses or CIDR subnets (IPv4 and
  IPv6) and a mode: `BlockBlacklisted` allows every address except blacklisted
  ones, `AllowWhitelistedOnly` allows only whitelisted ones. A whitelisted
  address is always allowed and a blacklisted one is always blocked, in both
  modes. IPv4 addresses mapped to IPv6 (`::ffff:a.b.c.d`) are matched as IPv4.
  Invalid entries throw `RError::InvalidInput` and leave the filter unchanged.
  The class is thread-safe
- `RHttpServer::setAccessFilter()` applies a filter to incoming connections.
  A refused connection is closed right after it is accepted, before the TLS
  handshake, and logged. Several servers can share one filter object, so the
  same rules apply on every port
- `RHttpAccessFilter::updated()` returns a copy with the rules from a Json
  object (`mode`, `whitelist`, `blacklist`) replaced, and `toJson()` returns
  the rules in the same form. Assigning one filter to another replaces all
  rules at once, so a shared filter can be changed while servers use it
- New actions `ip-filter-info` (GET) and `ip-filter-update` (POST) with
  `RCloudToolAction::requestIpFilterInfo()` / `requestIpFilterUpdate()` and
  `RCloudClient::requestIpFilterInfo()` / `requestIpFilterUpdate()`; results
  are delivered by the `RCloudClient::ipFilterAvailable()` signal

## Version 1.3.1

### Bug fixes

- A process could keep running after the application was closed while a request
  was pending, typically when the Cloud could not be reached. A request sent from
  a thread of the global thread pool waits for a reply which is delivered by the
  event loop of the thread `RHttpClient` lives in. Once that event loop ended the
  reply never arrived, the sender waited forever and the thread pool never
  finished. `RHttpClient` now aborts its pending request when the application is
  about to quit (`QCoreApplication::aboutToQuit`) and `sendRequest()` returns
  `RError::Connection` instead of waiting, also for requests sent after that
- `RHttpClient` left its pointer to the network reply uninitialized until the
  first request, so `abort()` called earlier used an invalid pointer
- `RFileManager` stored each synchronized file in Cloud several times. Local
  files were compared with the remote file list also before the first list was
  received (the first request was sent only after the refresh timeout) and with
  a list which did not include files the manager had just uploaded, so every
  local file looked missing in Cloud and was uploaded again on each directory
  change. Local and remote files are now compared only after a fresh remote file
  list has been received: `start()` requests it immediately and a local change
  requests a new one (postponed while other actions are running) instead of
  using the previous list. Results of uploads, updates and removals are applied
  to the remote file list right away
- A single save produced a burst of directory change notifications, each of
  which started a synchronization. `QFileSystemWatcher` delivers them
  asynchronously, so blocking its signals during the synchronization did not
  help. Changes are now collected until the local directory has not changed for
  two seconds
- `RFileManager` uploads new files with `requestFileReplace()` instead of
  `requestFileUpload()`, so Cloud removes any other file of the same name owned
  by the user and a file cannot be stored twice. The new file continues the
  version of the files it replaced
- Duplicate remote files (same name, same owner) are cleaned up: the most
  recently updated one is synchronized and the others are removed.
  `RFileManager::findRemoteFile()` returns the most recently updated one
- `RFileManager::findRemoteFile()` returned a file info with a random id
  instead of a null id when no remote file matched, because a default
  constructed `RFileInfo` gets a new id. Callers could not tell that the file
  was not found and used an id which does not exist in Cloud

### Improvements

- New unit test `tst_http_client` checks that a sender waiting in another thread
  is released when the application quits and that a request sent afterwards fails
  immediately. It needs no network

---

## Version 1.3.0

### Improvements

#### Native key and CSR generation on macOS

- `RSecurityKeyTool` generates private keys and certificate signing requests with
  the Apple Security framework instead of the `openssl` tool. RSA 4096 keys are
  created with `SecKeyCreateRandomKey` and stored as unencrypted PKCS#8 PEM files,
  the same format `openssl genpkey` writes, readable only by the owner. CSRs are
  signed with `SecKeyCreateSignature` (sha256WithRSAEncryption) and are byte for
  byte identical to those of `openssl req` for the same key and subject. Keys
  generated earlier by `openssl` (PKCS#8 or PKCS#1 PEM) can be used as well
- `RSecurityKeyTool` also writes the text form of a private key, identical to
  `openssl pkey -text -noout`, and a text summary of certificates built from
  `QSslCertificate`, which works with every Qt TLS backend
- `ROpenSslTool` passes key generation, CSR generation and the text output to
  `RSecurityKeyTool` when built with the `RANGE_NATIVE_KEY_TOOL` CMake option,
  which is on by default and only applies to macOS. The openssl configuration
  file is not needed in that case. `ROpenSslTool::isToolRequired()` tells whether
  the `openssl` tool is used
- `RPkcs`: DER and PEM encoding of RSA keys (PKCS#1, PKCS#8) and certificate
  signing requests (PKCS#10), independent of the cryptographic library
- Unit test `tst_security_key_tool` checks the generated files against Qt and the
  `openssl` tool

#### Host certificate verification

- `RHttpClientSettings::Verification` selects how the host certificate is verified:
  `FullVerification` (certificate chain and host name, the default),
  `CertificateVerification` (certificate chain only, host name is not checked) and
  `NoVerification`. It is set with `RHttpClientSettings::setVerification()` and
  stored with each Cloud session (`RCloudSessionInfo::setVerification()`) as
  `"verification": "full" | "certificate" | "none"` in the `host` object. Sessions
  saved without it use full verification
- `CertificateVerification` suits a server reached by its IP address whose
  certificate is issued by a private certificate authority set as the session's
  host certificate (`RTlsTrustStore`)
- `RHttpClient` verifies the peer (`QSslSocket::VerifyPeer`). SSL errors which the
  selected verification does not ignore abort the TLS handshake before any request
  data is sent, and are logged as errors. Ignored errors are logged as warnings

#### RHttpServer

- Requests are processed in the server's own thread pool instead of the global
  one, so long-running jobs in the global pool can no longer starve request
  processing. Its size is set with the new `RHttpServerSettings` setting
  `maxRequestThreads` (`getMaxRequestThreads()` / `setMaxRequestThreads()`,
  default 64; `validate()` rejects 0)

#### RHttpClient

- `sendRequest()` returns as soon as the reply arrives. Previously it polled
  with a one-second sleep, adding up to a second to every request
- Connections (and TLS sessions) are kept open and re-used between requests.
  Previously the connection cache was cleared before every request; now it is
  cleared only when the settings change
- The TLS configuration (system CA certificates, client certificate and key) is
  built once instead of being loaded and parsed for every request, and is
  rebuilt when the settings change. Certificate or key files replaced on disk
  therefore take effect only after `setHttpClientSettings()` is called or a new
  client is created, and the certificate expiry warning is logged once per
  configuration instead of on every request

#### Includes

- `rcl_cloud_client.h` forward declares `RToolTask` instead of including
  `rbl_tool_task.h`, and unused Qt includes are removed from public headers and
  source files. Tests include `<QTest>` instead of the larger `<QtTest>`. Code that
  received these headers through this library has to include them directly

### Bug fixes

- Subject fields with characters outside ASCII, such as `Žilina`, were stored
  in the CSR in a mangled form (`Å½ilina`), as `openssl req` was not given
  `-utf8`. CSRs generated with `RSecurityKeyTool` store them correctly
- `RHttpClient` did not verify the host certificate (`QSslSocket::VerifyNone`).
  A certificate issued by an untrusted authority or for another host name was
  accepted, and the reported SSL errors were only logged. Such connections are now
  refused unless the verification is relaxed
- `RHttpServer::stop()` answers every request still waiting for a reply
  ("Server is shutting down"), refuses new ones and waits for the request
  threads to finish. Previously request threads could still use the server
  object after it had been destroyed
- `RHttpServer` no longer writes the authentication token to the log when
  authentication fails; only its length is logged
- `RHttpClient::sendRequest()` no longer waits forever when given an
  unsupported HTTP method; it returns an `InvalidInput` error

---

## Version 1.2.0

### Improvements

- `RHttpServerSettings`: new `maxConnections` and `maxConnectionsPerHost` settings
  (`getMaxConnections()` / `setMaxConnections()`, `getMaxConnectionsPerHost()` /
  `setMaxConnectionsPerHost()`), defaults 1000 and 20
- `RHttpServer` enforces the connection limits through `QHttpServerConfiguration`
  and logs them on start
- `RHttpServerSettings::validate()` rejects `maxConnectionsPerHost` greater than
  `maxConnections`
- Rate limiting, maximum body size and connection limits are always applied; the
  fallback for Qt older than 6.10 was removed
- Translations to Czech, German, Spanish, French, Italian, Polish and Ukrainian
  added in addition to English and Slovak

---

## Version 1.1.0

### Improvements

- New AI query data types: `RAIQuery` (the user's `question` plus an optional
  referenced Cloud file `fileId` / `fileDescription`, free-form `context` and
  preferred response `language`), wrapped by `RCloudAIQueryRequest` (application,
  model, query) and answered by `RCloudAIQueryResponse` (`id`, `status`, response
  message)
- AI queries are processed asynchronously: the new `ai-query` action is acknowledged
  immediately and the answer is fetched with the new `ai-query-result` action,
  repeated until `status` turns from `pending` to `completed`
- New client/action surface for AI queries: `RCloudAction` gains the `ai-query` and
  `ai-query-result` actions; `RCloudToolAction` the `AIQuery` / `AIQueryResult` types
  (`requestAIQuery()` / `processAIQueryResponse()`, `requestAIQueryResult()` /
  `processAIQueryResult()`); `RCloudClient` the `requestAIQuery()` and
  `requestAIQueryResult()` requests, reporting through the `aiQueryResponseAvailable()`
  and `aiQueryResultAvailable()` signals
- `RHttpClient`: added support for the HTTP `DELETE` method
- `RFileManager`: new `findRemoteFile()` returning the file info of a synchronized
  remote file matching given local file name. File name and ownership are matched
  the same way as when local and remote file lists are compared. Already known
  remote files are searched, no file listing is requested, so a running
  synchronization is not disturbed

### Removals

- Removed the incomplete `query` action, superseded by `ai-query`. It was never
  handled server-side and always resolved as an unknown action. This drops
  `RCloudAction::Action::Query`, `RCloudToolAction::Query` with `requestQuery()`
  and `processQueryResponse()`, and `RCloudClient::requestQuery()` with the
  `queryResultAvailable()` signal

### Bug fixes

- Fixed double-delete and lost-wakeup races in HTTP server handlers
- `ai-query` was sent as HTTP GET, silently dropping the request body; it is now
  sent as POST

---

## Version 1.0.2

### Improvements

- Added max body size

### Bug fixes

- Missing object parrent results in memory leak

---

## Version 1.0.1

### Improvements

- Added unit tests based on QTest framework

---

## Version 1.0.0

### Improvements

- `RHttpMessage`: request headers support added (`requestHeaders` field,
  `getRequestHeaders()`, `setRequestHeaders()`)
- `RCloudToolAction`: new `Query` action type with `requestQuery()` and
  `processQueryResponse()`
- `RFileTools` moved to `range-base-lib`

### Bug fixes

- Fixed crash in `RHttpClient` on null pointer
