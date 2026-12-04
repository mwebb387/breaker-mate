# Feature Specification: Pico Wi-Fi Hotspot with Hello World Page

**Feature Branch**: `001-wifi-hotspot-hello-page`

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "Add a feature to the raspberri pi that sets it up as a wifi connection point/hotspot. This feature should also inlclude the abiltiy to (after connecting) navigate to the PIs IP address and have a simple "Hello World" web page served to me."

## Clarifications

### Session 2026-12-03

- Q: Which security mode should the hotspot use? → A: Open network with no passphrase, for now.
- Q: What network name should the hotspot advertise? → A: BreakerMate.
- Q: Which private address should the device use on its network? → A: 192.168.4.1, with clients assigned 192.168.4.2–192.168.4.254.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Join the Device's Wi-Fi Network (Priority: P1)

A person powers on the device and, from a phone or laptop, sees a Wi-Fi network
advertised by the device. They join it by selecting the documented network name;
no passphrase is required, and there are no cables, app, or manual network
configuration.

**Why this priority**: Without a working access point, no other part of the feature
is reachable. This alone delivers the core "hotspot" value.

**Independent Test**: Power-cycle the device, scan for Wi-Fi networks on a phone or
laptop, join the advertised network, and confirm the connection succeeds and the
client receives a usable network address automatically.

**Acceptance Scenarios**:

1. **Given** the device is powered off, **When** it is powered on and allowed to
   start, **Then** a Wi-Fi network with the documented name becomes visible to
   nearby devices within 30 seconds.
2. **Given** the advertised network is visible, **When** a user selects it,
   **Then** the connection succeeds without a passphrase and the client is given
   network settings automatically without manual address entry.
3. **Given** a client is already connected, **When** a second client joins the same
   network, **Then** both clients remain connected and usable.

---

### User Story 2 - View the Hello World Page (Priority: P1)

After joining the network, the user opens a browser, navigates to the device's
documented address, and sees a simple page that says "Hello World".

**Why this priority**: This is the visible outcome the feature exists to provide and
proves the device is reachable over the network it created.

**Independent Test**: Join the device's Wi-Fi network, open a browser, enter the
documented device address, and confirm a page displaying "Hello World" loads.

**Acceptance Scenarios**:

1. **Given** a client is connected to the device's network, **When** the user opens
   `http://192.168.4.1` in a browser, **Then** a page containing the text
   "Hello World" is displayed within 5 seconds.
2. **Given** the Hello World page is displayed, **When** the user reloads it,
   **Then** the same page is served again successfully.
3. **Given** a connected client, **When** the user requests a path other than the
   page address, **Then** the device responds with a clear "not found" result
   rather than hanging or dropping the connection.

---

### User Story 3 - Reliable Everyday Operation (Priority: P2)

The hotspot and page keep working over repeated use: clients disconnect and
reconnect, several people use it at once, and the device runs for long periods
without needing a restart.

**Why this priority**: A demo that works once is not useful. Stability makes the
feature trustworthy for ongoing use.

**Independent Test**: Leave the device running for 24 hours while connecting,
disconnecting, and reloading the page from multiple clients, and confirm the
network stays available and the page still loads.

**Acceptance Scenarios**:

1. **Given** the device has been running for an extended period, **When** a new
   client joins, **Then** the network is still available and the page still loads.
2. **Given** a client disconnects unexpectedly, **When** it reconnects, **Then** it
   receives network settings automatically and can load the page again.
3. **Given** the maximum supported number of clients is connected, **When** one
   more client attempts to join, **Then** the existing clients are unaffected and
   the extra client is refused gracefully.

---

### Edge Cases

- The device is powered on where many other Wi-Fi networks exist; the advertised
  network must still be identifiable by its documented name.
- A client has a saved profile for the same network name but different security
  settings; that client's join attempt may fail, and the device remains available
  to other clients.
- A client has a manually configured address that conflicts with the device's
  network; the device must not lose its own address or stop serving the page.
- Two clients request the page at the same time; both receive the complete page.
- A browser sends a request for a missing path or an unsupported request; the
  device responds promptly with an error result and stays available.
- A client connects but never opens the page; it must not block other clients.
- The device is power-cycled repeatedly; it returns to the same network name and
  address every time without manual intervention.
- No client is connected for a long period; the network remains discoverable.
- The device cannot start its wireless network (for example, due to an internal
  failure); the failure is observable to the user and the device retries rather
  than silently appearing healthy.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: On every startup, the device MUST automatically begin advertising a
  Wi-Fi network without requiring a button press, cable, or companion app.
- **FR-002**: The advertised network MUST be named `BreakerMate` and MUST be
  recognizable as belonging to this device among nearby networks.
- **FR-003**: The device MUST accept client connections without a passphrase
  (open network) for this version.
- **FR-004**: The device MUST provide connected clients with usable network
  settings automatically, so no client-side manual address configuration is needed.
- **FR-005**: The device MUST be reachable at `192.168.4.1` on the network it
  creates, and that address MUST remain the same across restarts.
- **FR-006**: The device MUST serve a web page at that address whose visible content
  includes the text "Hello World".
- **FR-007**: The page MUST be served successfully to any standard browser on a
  connected client without additional software or plugins.
- **FR-008**: Requests for paths other than the page address MUST receive a clear
  "not found" response and MUST NOT disrupt the device or other clients.
- **FR-009**: The device MUST support at least four clients connected at the same
  time, and each MUST be able to load the page.
- **FR-010**: The network and page MUST remain available across client
  disconnects, reconnects, and repeated page requests without a device restart.
- **FR-011**: The network name and security mode MUST be changeable by whoever
  builds the device without editing application logic.
- **FR-012**: The device MUST NOT require an internet connection, upstream network,
  or external service for any part of this feature.
- **FR-013**: If the wireless network cannot be started, the device MUST make the
  failure observable and MUST retry automatically.

### Key Entities *(include if data involved)*

- **Hotspot Network**: The wireless network the device creates. Key attributes:
  network name (`BreakerMate`), security mode (open in this version), device
  address on that network, and the maximum number of clients.
- **Client Device**: A phone, laptop, or other Wi-Fi-capable device that joins the
  hotspot. Key attributes: assigned network address, connection state.
- **Web Page Response**: The result returned when a client requests the device
  address. Key attributes: requested path, outcome (success or not found), and
  visible content.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: From a cold start, the device's network is discoverable by a standard
  phone or laptop within 30 seconds, and a user can join it within 60 seconds.
- **SC-002**: A connected user can load the Hello World page in under 5 seconds
  after entering the device address.
- **SC-003**: 100% of page loads display the text "Hello World" with no missing or
  partial content.
- **SC-004**: At least four clients can be connected and load the page at the same
  time without any client being dropped or receiving a partial page.
- **SC-005**: 100 consecutive page reloads from a connected client succeed.
- **SC-006**: 100% of standard clients that join the network obtain usable network
  settings without manual configuration.
- **SC-007**: The network remains discoverable and the page remains reachable after
  24 hours of continuous operation.
- **SC-008**: After an unexpected client disconnect, the same client can reconnect
  and load the page within 30 seconds without restarting the device.

## Assumptions

- The feature runs on the existing Pico 2 W hardware using its built-in wireless
  capability; no additional radio hardware is required.
- The hotspot is self-contained: it does not bridge to, extend, or share an
  upstream internet connection.
- The network operates on the 2.4 GHz band, which is what typical phones and
  laptops expect for a simple hotspot.
- The network is open (no passphrase) for this version. Any device within range
  can join and observe unencrypted traffic; this is acceptable for local
  development only and is expected to be secured before any wider deployment.
- The device address is the fixed private address `192.168.4.1`; clients are
  assigned addresses in `192.168.4.2`–`192.168.4.254`. Both are documented for
  users in the project README.
- The web page is a single, static page. There is no authentication, user input,
  dynamic content, or configuration interface in this version.
- Up to four simultaneous clients is sufficient for the intended use; additional
  clients may be refused gracefully.
- Configuration is performed by rebuilding the firmware; runtime reconfiguration,
  captive portal, and persistence of settings are out of scope.
- Users have a standard browser and a device with Wi-Fi enabled.
- HTTPS, custom domain names, and service discovery (such as mDNS) are out of
  scope for this version.
