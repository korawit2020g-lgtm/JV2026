# Portable x64 Server configuration tools

Run these tools explicitly on the final Windows server. Visual Studio is not
required. Nothing in this directory installs, starts, or schedules game servers.
No encrypted .scfg, machine hash, account, password, or development-host DSN is
supplied. The EXE and its four genuine x64 DLLs must remain together.

1. Install the four new databases and 64-bit ODBC DSNs using ../Database/README.md.
   Default catalog and DSN names are Juver2026_RanUser, Juver2026_RanGame,
   Juver2026_RanLog and Juver2026_RanShop. A different DatabasePrefix must match
   the database installer, all four configs and the topology rows.
2. Open 64-bit Windows PowerShell in this Tools directory. Generate plaintext
   import templates with the actual advertised IPv4 address, for example:

       .\New-ServerConfigTemplates.ps1 -ServerIP 192.0.2.10

   192.0.2.10 is a documentation example; replace it with your server address.
   RuntimeRoot defaults to the Server directory above Tools. An explicit path
   is supported with -RuntimeRoot 'E:\Ran\Server'. SessionIP defaults to ServerIP;
   specify -SessionIP for a separate Session endpoint. Optional ServerGroup
   defaults to 1. DatabasePrefix defaults to Juver2026. UserDSN, GameDSN, LogDSN,
   ShopDSN and all eight service/control ports can be specified separately.
   Existing templates are preserved unless -Force is explicitly supplied.
3. Run .\Open-ServerSetting.ps1 (or pass the same -RuntimeRoot). This opens only
   the genuine x64 configuration GUI. Directly opening ServerSetting.exe from
   Tools also selects its parent Server directory. Standalone use supports:

       ServerSetting.exe --runtime-root "E:\Ran\Server"

4. For each role, click Import and select its Tools\ConfigTemplates\Server*.cfg.
   Review the Basic, Database, Session/Login/Agent and Field pages. Set the real
   server/session/agent/field addresses, ports and database details consistently.
   Click Build Hash on the Basic page ON THE FINAL SERVER. This uses the original
   RPCID and MD5 machine-binding implementation; it does not bypass the guard.
5. For Windows integrated SQL authentication, keep database UID and password
   empty. The Windows account running the server needs SQL rights on all four
   databases; elevated DSN creation does not grant the runtime account SQL rights.
   The DSNs must be 64-bit. System DSNs are visible to the intended service/user
   account; a User DSN is visible only to the Windows account that created it.
   If using SQL authentication instead, enter the intended credentials only in
   the GUI Database page, with matching DSNs. These scripts never ask for, print,
   or store a password. Do not place credentials into the plaintext templates.
6. If changing a Field row, double-click the row (channel 0 / field 0), edit it
   and click the Field page Save before leaving it. The main Save commits Basic,
   Database and Session/Login/Agent edits. Save the encrypted files as exactly:

       <RuntimeRoot>\cfg\ServerSession.scfg
       <RuntimeRoot>\cfg\ServerLogin.scfg
       <RuntimeRoot>\cfg\ServerAgent.scfg
       <RuntimeRoot>\cfg\ServerField.scfg

   The GUI honors the directory chosen in Load/Save. It uses the existing CCfg
   VERSION7 encrypted serializer. Load each saved file again and check the
   settings before separately choosing to start anything on the server machine.

Default single-machine topology (editable):

| Role | Native type | Service port | Control port |
|---|---:|---:|---:|
| Session | 2 | 32001 | 32101 |
| Login | 1 | 32002 | 32102 |
| Agent | 4 | 32003 | 32103 |
| Field | 3 | 32004 | 32104 |

Group is 1; server number, field and channel are 0; one channel, 140 clients.
ServerVersion and PatchVersion both default to 1 and can be specified in the
template script or edited in the Basic GUI page. Configure the client helper
with matching -ServerVersion 1 -PatchVersion 1 for these defaults.
Use the database kit's explicit -SeedTopology option for matching group 1 /
Agent server 0 rows. Client configuration must point to the same Login IPv4 and
32002 (or the chosen LoginPort). Control ports are local server control/IPC
identifiers; the client must use the Login service port.

The plaintext template selects the normal SP_MINCOMS provider (0), ordinary
account/character logic (testserver 0), and GameGuard authentication enabled.
Enabling GameGuard requires the genuine vendor x64 GameGuardSdk2 backend described
in the main package documentation. For an explicitly chosen private environment
without that optional vendor authentication, generate with -GameGuardAuth $false
or clear its GUI checkbox. The loader fails closed when it is enabled but absent;
no success stub is supplied. Machine binding remains active in either case.

After moving to another machine, rebuild all four hashes there and save again.
Keep generated .scfg files private because they can contain SQL credentials and
machine identifiers. Use a directory shorter than MAX_PATH that is representable
in the destination Windows ANSI code page; the legacy GUI is not a Unicode app.

Validation performed for this package: Release|x64 ServerSetting builds with zero
errors; PE/import inspection confirms x64 and bundled non-system DLL dependencies;
PowerShell scripts pass syntax parsing. No packaged GUI/server process was launched.