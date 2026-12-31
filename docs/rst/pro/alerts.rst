.. include:: ../exports/alias.include

.. _pro_alerts:

Alert Rules and Alerts |Pro|
============================

*Fast DDS Statistics Backend Pro* has an alert engine that watches the monitored domains. It can watch statistics,
entity statuses, the samples of a topic, the entities that come and go, and data type conflicts. It replaces
|set_alert-api|, described in :ref:`statistics_backend_set_alert`.

The engine uses three concepts, defined in the ``eprosima::statistics_backend::alerts`` namespace:

* A **rule** (|alerts::Rule-api|) says what to watch and which condition is a problem.
* An **alert** (|alerts::Alert-api|) is one problem found by a rule. It has a state, and it is updated while the problem
  lasts instead of being created again.
* An **occurrence** (|alerts::Occurrence-api|) is each time the condition of the rule held. An alert counts its
  occurrences.

An alert is in one of these states:

.. list-table::
    :header-rows: 1
    :widths: 20 80

    * - State
      - Meaning
    * - ``FIRING``
      - The condition holds, or it held too recently to consider the alert resolved.
    * - ``ACKNOWLEDGED``
      - Still firing, but a user has taken note of it. It keeps counting occurrences without notifying,
        unless its severity is escalated.
    * - ``RESOLVED``
      - No longer firing. It reopens if the condition holds again within the ``reopen_window`` of the rule. After that
        time, a new alert is created instead.

Creating a rule
---------------

|add_alert_rule-api| adds a rule and returns its identifier:

.. literalinclude:: /code/StatisticsBackendProTests.cpp
    :language: c++
    :start-after: //CONF-PRO-ALERT-RULE-STATISTIC-EXAMPLE
    :end-before: //!
    :dedent: 8

.. important::

   A rule on a statistic does not start collecting it. Enable its reader with |enable_statistics_reader-api| (see
   :ref:`pro_statistics_control`), or the rule never has a value to evaluate.

What a rule watches
^^^^^^^^^^^^^^^^^^^

.. list-table::
    :header-rows: 1
    :widths: 25 25 50

    * - ``source``
      - Field to set
      - What is evaluated
    * - ``STATISTIC``
      - ``data_kind``
      - A |DataKind-api| of an entity.
    * - ``MONITOR_SERVICE``
      - ``status_kind``
      - A |StatusKind-api| of an entity.
    * - ``TOPIC_FIELD``
      - ``topics``, ``field_path``
      - A member of the samples of a topic, such as ``pose.position.x``.
    * - ``TOPIC``
      - ``topics``
      - The arrival of the samples of a topic.
    * - ``CUSTOM_SERIES``
      - ``series``
      - Values computed by the application (see :ref:`pro_alerts_custom_series`).
    * - ``ENTITY_LIFECYCLE``
      - ``entity_kind``
      - The text ``discovered`` or ``undiscovered``, when an entity appears or leaves.
    * - ``DATA_TYPE_CONFLICT``
      - None
      - The number of topics with a definition of a type other than the one in use (see
        :ref:`pro_type_conflicts`).

Rules with source ``TOPIC_FIELD`` or ``TOPIC`` subscribe to the topic by themselves, so it does not need to be spied:

.. literalinclude:: /code/StatisticsBackendProTests.cpp
    :language: c++
    :start-after: //CONF-PRO-ALERT-RULE-TOPIC-EXAMPLE
    :end-before: //!
    :dedent: 8

For the source ``STATISTIC``, two kinds of data are not evaluated as they are reported:

* |FASTDDS_LATENCY-api| is evaluated in microseconds, not in nanoseconds.
* Counters are evaluated as a rate per second over the last 5 seconds.

Conditions
^^^^^^^^^^

.. list-table::
    :header-rows: 1
    :widths: 25 75

    * - ``condition``
      - Holds when
    * - ``THRESHOLD``
      - The value is over or under ``threshold``, as ``comparison`` says (``GREATER`` or ``LESS``).
    * - ``ABS_THRESHOLD``
      - The same, for the absolute value.
    * - ``RATE_OF_CHANGE``
      - The same, for the change of the value per second.
    * - ``EQUALS``
      - The value equals the first one of ``match_values``.
    * - ``IN_SET``
      - The value equals one of ``match_values``.
    * - ``CHANGES``
      - The value is different from the previous one.
    * - ``NO_SAMPLE``
      - There has been no sample for ``threshold`` seconds. Only for rules with source ``TOPIC``.
    * - ``COUNTER_INCREASE``
      - A cumulative counter went up. The increase is added to the occurrences of the alert.

Set ``has_clear_threshold`` and ``clear_threshold`` to add hysteresis: once the alert is firing, the value must go past
``clear_threshold`` to clear it. This prevents an alert from being raised and resolved repeatedly when the value moves
around the threshold.

Scope
^^^^^

A rule applies to everything unless its scope is limited. All the fields that are set must match:

* ``domain``: the |EntityId-api| of a domain. It is only valid for the current session.
* ``domains``: names of domains, which stay the same across sessions. For a domain monitored by number, its name is
  that number (``"0"``).
* ``hosts``, ``users``, ``topics``: names. The entity must match one of each list. An empty list, or the entry
  ``"ALL"``, matches anything.
* ``process``, ``guid``: a single process or entity. Empty matches anything.
* ``entity_kind``: only entities of this |EntityKind-api|.

``split_by`` sets what each alert of the rule stands for: one alert per ``ENTITY`` (the default), per publishing
``WRITER``, per ``INSTANCE`` of the topic, or a single alert for the whole rule (``NONE``).

Timing and severity
^^^^^^^^^^^^^^^^^^^

.. list-table::
    :header-rows: 1
    :widths: 25 20 55

    * - Field
      - Default
      - Meaning
    * - ``severity``
      - ``WARNING``
      - ``INFO``, ``WARNING``, ``ERROR`` or ``CRITICAL``.
    * - ``hold_for``
      - 0
      - Time that the condition must hold before the alert is raised.
    * - ``quiet_to_resolve``
      - 0
      - Time without the condition holding before the alert is resolved. With 0, it is resolved as soon as it clears.
    * - ``reopen_window``
      - 5 minutes
      - Time during which a resolved alert reopens instead of creating a new one.
    * - ``notify_every``
      - 60 seconds
      - Minimum time between two notifications of the same alert, except when its severity is escalated, which is
        notified immediately. Occurrences are always counted.
    * - ``escalate_after``
      - 0 (never)
      - Time firing after which the severity is raised to ``escalate_to``.

Built-in rules
--------------

These rules exist from the start and are enabled. They can be changed or disabled, but not removed:

.. list-table::
    :header-rows: 1
    :widths: 25 15 60

    * - Name
      - Severity
      - Raised when
    * - Incompatible QoS
      - ``ERROR``
      - An endpoint has remote endpoints with an incompatible QoS policy.
    * - Inconsistent topic
      - ``ERROR``
      - An endpoint reports an inconsistent topic. Resolved after 60 seconds without new reports.
    * - Deadline missed
      - ``WARNING``
      - A deadline is missed. Resolved after 30 quiet seconds.
    * - Samples lost
      - ``WARNING``
      - Samples are lost. Resolved after 30 quiet seconds.
    * - Liveliness lost
      - ``WARNING``
      - A data writer loses its liveliness. Resolved after 30 quiet seconds.
    * - Writer not alive
      - ``WARNING``
      - A data reader has matched data writers that are not alive.
    * - Participant left
      - ``INFO``
      - A participant is undiscovered. Resolved when it is discovered again, or after 10 minutes.
    * - Data type conflict
      - ``WARNING``
      - A domain has a :ref:`data type conflict <pro_type_conflicts>`. Resolved when the conflict ends.

Managing rules
--------------

* |get_alert_rules-api| returns all the rules, including the built-in ones.
* |update_alert_rule-api| replaces the rule with the same ``id``. Its alerts are kept, but the open ones are resolved if
  the change affects what the rule watches (its source, data, topics, condition or ``split_by``) or leaves them out of
  its scope.
* |set_alert_rule_enabled-api| turns a rule on or off. Turning it off resolves its open alerts.
* |remove_alert_rule-api| removes a rule and its alerts.
* |get_alert_rule_latest_values-api| returns the last value that a rule saw from each thing it watches, even if it never
  raised an alert. Use it to check that a new rule is watching what it should.
* |alert_rule_breaches-api| tells whether a single value meets the condition of a rule, without considering its timing.

Except |get_alert_rules-api| and |get_alert_rule_latest_values-api|, these functions return ``false`` if the rule does
not exist (|alert_rule_breaches-api| takes the rule itself). |remove_alert_rule-api| also returns ``false`` for a
built-in rule, which cannot be removed.

Being notified
--------------

|DomainListener::on_alerts_changed-api| is a new callback of |DomainListener-api|. It receives the alerts that were
raised, reopened, acknowledged, resolved, updated or removed, or that have new occurrences:

.. literalinclude:: /code/StatisticsBackendProTests.cpp
    :language: c++
    :start-after: //CONF-PRO-ALERTS-LISTENER-EXAMPLE
    :end-before: //!

Changes are grouped. The callback is called at most a few times per second for each domain, and each alert appears once
with its latest state. Its ``CallbackKind`` is ``ON_ALERTS_CHANGED``.

.. _pro_alerts_scripts:

Running a script
^^^^^^^^^^^^^^^^

A rule can also run a script when one of its alerts is raised. While the alert is firing, the script runs again with new
occurrences, at most once every ``notify_every``, and when its severity is escalated:

.. literalinclude:: /code/StatisticsBackendProTests.cpp
    :language: c++
    :start-after: //CONF-PRO-ALERT-SCRIPT-EXAMPLE
    :end-before: //!
    :dedent: 8

|add_alert_script_notifier-api| returns ``INVALID_NOTIFIER_ID`` if the script does not exist or is not executable.

The script gets the message of the alert in the environment variable ``DDS_MONITOR_MESSAGE``, and also as its only
argument. The message can contain names and values that come from the network, so the backend never passes it through a
shell. Quote it in the script too.

.. important::

   On Windows, batch files (``.bat``, ``.cmd``) do not get the argument, because ``cmd`` could run part of the message
   as a command. Read the variable with ``setlocal EnableDelayedExpansion`` and ``!DDS_MONITOR_MESSAGE!``.

Querying alerts
---------------

|query_alerts-api| returns the alerts that match an |alerts::Filter-api|. Empty fields of the filter match everything:

.. literalinclude:: /code/StatisticsBackendProTests.cpp
    :language: c++
    :start-after: //CONF-PRO-ALERT-QUERY-EXAMPLE
    :end-before: //!
    :dedent: 8

.. list-table::
    :header-rows: 1
    :widths: 40 60

    * - Function
      - Returns
    * - |get_alert_occurrences-api|
      - The occurrences of an alert between two times. Each alert keeps its last 1000.
    * - |query_alert_occurrences-api|
      - The occurrences of all the alerts that match a filter.
    * - |get_alert_occurrence_sample-api|
      - The topic sample or status report that caused an occurrence. It is kept only for those that raised the alert and
        for the latest ones.
    * - |get_alert_firing_intervals-api|
      - The periods that an alert spent firing.
    * - |get_alert_histogram-api|
      - The number of occurrences per time bin. It is exact to 1 second for the last hour, and to 1 minute for the last
        day.
    * - |get_alert_history-api|
      - What happened to an alert: when it was raised, reopened, acknowledged (by whom and why), resolved...

Acting on alerts
----------------

* |acknowledge_alert-api| marks a firing alert as known, with an optional note and user name.
  |set_alert_acknowledgement_note-api| changes the note, and |unacknowledge_alert-api| takes the acknowledgement back.
* |resolve_alert-api| resolves an alert by hand. It reopens if its condition holds again.
* |mute_alerts-api| silences an alert, all the alerts of a rule, or all the alerts of an entity until a given time. Muted
  alerts keep counting occurrences. A time at or before the epoch ends the mute.

.. literalinclude:: /code/StatisticsBackendProTests.cpp
    :language: c++
    :start-after: //CONF-PRO-ALERT-MUTE-EXAMPLE
    :end-before: //!
    :dedent: 8

.. _pro_alerts_custom_series:

Rules on values of the application
----------------------------------

For a rule with source ``CUSTOM_SERIES``, the application computes the values and gives them to the engine with
|push_alert_rule_values-api|. Each value has a timestamp, and the ``subject`` argument says what the values are about.
Optionally, each value can carry a JSON object with the data it was computed from, which is kept with the occurrence.

When the series no longer exists, call |resolve_alert_rule_alerts-api| to resolve its open alerts with a reason.

|alert_field_value-api| extracts the value at a path, such as ``ranges[3]``, from a sample in JSON format. It reads the
path in the same way as the ``TOPIC_FIELD`` rules.

Saving and evaluating offline
-----------------------------

|export_alert_log-api| returns every alert, with its occurrences, firing periods and history, as JSON.
|import_alert_log-api| loads that log back as history: the alerts are resolved and are not evaluated again.
Files written by |dump_database-api| include the alert log, and |load_database-api| restores it (see
:ref:`statistics_backend_dump_load`). Rules are not part of the log.

|evaluate_alert_rule_offline-api| evaluates a rule over the values of a recording, given as a list of
|alerts::OfflineRuleInput-api|. Times such as ``hold_for`` are measured with the timestamps of the samples. The result
replaces the alerts that the rule had, and no notifier is run.

.. _pro_alerts_migration:

Migrating from set_alert
------------------------

|set_alert-api| is **deprecated** in *Fast DDS Statistics Backend Pro*, and it is kept for one release. It still triggers
|DomainListener::on_alert_triggered-api| and |DomainListener::on_alert_timeout-api|, and it also adds an equivalent rule
with the same name:

.. list-table::
    :header-rows: 1
    :widths: 25 75

    * - |AlertKind-api|
      - Rule
    * - |AlertKind::NEW_DATA-api|
      - ``STATISTIC`` on |DATA_COUNT-api|, ``GREATER`` than 0.
    * - |AlertKind::NO_DATA-api|
      - ``STATISTIC`` on |SUBSCRIPTION_THROUGHPUT-api|, ``LESS`` than ``threshold``.

|remove_alert-api| removes both. To be notified of a silent topic, a ``TOPIC`` rule with the condition ``NO_SAMPLE`` is
more direct: it watches the samples themselves and needs no statistics.
