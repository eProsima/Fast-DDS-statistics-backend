.. include:: ../exports/alias.include

.. _pro_licensing_safety:

Licensing and Safety |Pro|
==========================

|check_license-api| validates the eProsima license for *Fast DDS Statistics Backend Pro* at process startup. It
is a free function, not a member of |StatisticsBackend-api|, since it validates the library itself rather than
any monitor state.

If the *Fast DDS* library in use verifies licenses by itself, its result is final. In that case only a valid *Fast DDS
Pro* license is accepted, either in the license file or embedded in the library. Otherwise, |check_license-api| validates
the license file as described below.

The license file is read from ``$FASTDDSHOME/licenses/eprosima_license.lic``, falling back to
``~/.config/fastdds/licenses/eprosima_license.lic`` on Linux when ``FASTDDSHOME`` is unset. It accepts a
*Fast DDS Pro* license, a *Safe DDS* license, or both; the license is considered valid if at least one of them
currently validates. If neither is present or valid, |check_license-api| returns ``false``:

.. literalinclude:: /code/StatisticsBackendProTests.cpp
    :language: c++
    :start-after: //CONF-PRO-CHECK-LICENSE-EXAMPLE
    :end-before: //!
    :dedent: 8

In this second case, the cryptographic check runs at most once per process lifetime. Every subsequent call to |check_license-api|
returns the cached result, so it is cheap to call from more than one place (for example, both at startup and
again before enabling a Pro-only feature).

Showing the license details
---------------------------

|get_license_info-api| describes the license that |check_license-api| validates, for example to show it in an *About*
dialog:

.. literalinclude:: /code/StatisticsBackendProTests.cpp
    :language: c++
    :start-after: //CONF-PRO-LICENSE-INFO-EXAMPLE
    :end-before: //!
    :dedent: 8

|LicenseInfo-api| contains the ``product`` (``Fast DDS Pro`` or ``Safe DDS``), the ``holder``, the ``license_id``, the
``usage``, the validity dates (``not_before`` and ``expires_at``), and ``running_time_minutes``, the time that a process
can run with that license (0 if there is no limit).

``found`` is ``false``, and the rest is empty, if there is no correctly signed license file, if the license is embedded in
*Fast DDS*, or if this build of the library does not verify licenses. For this reason, use |check_license-api|, and not
``found``, to know if the license is valid.
