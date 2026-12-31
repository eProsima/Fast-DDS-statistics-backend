.. include:: ../exports/alias.include

.. _types_notifier:

Notifier
========

Alerts can have notification mechanisms attached, which perform an action
when the alert is triggered. The ``Notifier`` class represents these notification mechanisms.

Currently, the only available notifiers are script notifiers,
which execute a user-defined script when the alert is triggered. The script path is passed as
a parameter of |set_alert-api|.

.. note::
   *Fast DDS Statistics Backend Pro* also runs scripts from :ref:`alert rules <pro_alerts_scripts>`, and passes the
   message to the script in the environment variable ``DDS_MONITOR_MESSAGE``.




