.. include:: ../exports/alias.include

.. _statistics_backend_get_status_data:

Get status data
---------------

|get_status_data-api| is a template that retrieves a monitor service status data sample of a given |StatusKind-api|
(for all the reported |StatusKind-api|, see :ref:`types_status_kind`).

The function takes the sample as an argument, along with the |EntityId-api| of the entity whose status is
requested, and fills it with the most recent status data of that kind.

Only |PARTICIPANT-api|, |DATAWRITER-api| and |DATAREADER-api| have associated status data. The following table
describes which |StatusKind-api| each of these :ref:`entities<types_entity_kind>` has:

+-------------------------------+-----------------+----------------+----------------+
|StatusKind                     ||PARTICIPANT-api|||DATAWRITER-api|||DATAREADER-api||
+===============================+=================+================+================+
| |PROXY-api|                   | Yes             | Yes            | Yes            |
+-------------------------------+-----------------+----------------+----------------+
| |CONNECTION_LIST-api|         | Yes             | Yes            | Yes            |
+-------------------------------+-----------------+----------------+----------------+
| |INCOMPATIBLE_QOS-api|        | No              | Yes            | Yes            |
+-------------------------------+-----------------+----------------+----------------+
| |LIVELINESS_LOST-api|         | No              | Yes            | No             |
+-------------------------------+-----------------+----------------+----------------+
| |LIVELINESS_CHANGED-api|      | No              | No             | Yes            |
+-------------------------------+-----------------+----------------+----------------+
| |DEADLINE_MISSED-api|         | No              | Yes            | Yes            |
+-------------------------------+-----------------+----------------+----------------+
| |SAMPLE_LOST-api|             | No              | No             | Yes            |
+-------------------------------+-----------------+----------------+----------------+

.. .. todo::
.. | |INCONSISTENT_TOPIC-api|      | No              | Yes            | Yes            |
.. +-------------------------------+-----------------+----------------+----------------+

.. note::

  In *Fast DDS Statistics Backend Pro*, |INCONSISTENT_TOPIC-api| is also supported for |DATAWRITER-api| and
  |DATAREADER-api| since v4.3.0. Request it with an ``InconsistentTopicSample`` (see :ref:`types_status_kind`).

.. note::

  For entity transitions, |WARNING-api| status level takes precedence over |OK-api| level, and |ERROR-api| does over
  |WARNING-api| and |OK-api| levels.


|get_status_data-api| throws |BadParameter-api| in the following cases:

- If the |EntityId-api| does not reference an Entity contained in the database.
- If there is no specialization template for the requested |StatusKind-api|.
- If the |EntityKind-api| of the Entity doesn't have the associated |StatusKind-api|.

Every time new status data is available, the Domain Listener's |DomainListener::on_status_reported-api| callback is
called (for more information about |DomainListener-api| callbacks, see :ref:`listeners_domain_listener`).

.. _statistics_backend_get_status_data_examples:

Examples
^^^^^^^^

Applications using *Fast DDS Statistics Backend* can use the following example queries as a starting point.

Proxy example
""""""""""""""""""""""""""""""""""""""""""""

.. literalinclude:: /code/StatisticsBackendTests.cpp
   :language: c++
   :start-after: //CONF-GET-STATUS-DATA-PROXY
   :end-before: //!
   :dedent: 8

Connection List example
"""""""""""""""""""""""""""""""""""""

.. literalinclude:: /code/StatisticsBackendTests.cpp
   :language: c++
   :start-after: //CONF-GET-STATUS-DATA-CONNECTION-LIST
   :end-before: //!
   :dedent: 8

Incompatible QoS example
"""""""""""""""""""""""""""""""""""""""

.. literalinclude:: /code/StatisticsBackendTests.cpp
   :language: c++
   :start-after: //CONF-GET-STATUS-DATA-INCOMPATIBLE-QOS
   :end-before: //!
   :dedent: 8

.. .. todo::
..    Inconsistent Topic example
..    """"""""""""""""""""""""""""""""""""""""""""""""
..    *  |INCONSISTENT_TOPIC-api| status data not supported yet.

..    .. literalinclude:: /code/StatisticsBackendTests.cpp
..       :language: c++
..       :start-after: //CONF-GET-STATUS-DATA-INCONSISTENT-TOPIC
..       :end-before: //!
..       :dedent: 8

Liveliness Lost example
"""""""""""""""""""""""""""""""""""""""

.. literalinclude:: /code/StatisticsBackendTests.cpp
   :language: c++
   :start-after: //CONF-GET-STATUS-DATA-LIVELINESS-LOST
   :end-before: //!
   :dedent: 8

Liveliness Changed example
"""""""""""""""""""""""""""""""""""""""

.. literalinclude:: /code/StatisticsBackendTests.cpp
   :language: c++
   :start-after: //CONF-GET-STATUS-DATA-LIVELINESS-CHANGED
   :end-before: //!
   :dedent: 8

Deadline Missed example
"""""""""""""""""""""""""""""""""""""""

.. literalinclude:: /code/StatisticsBackendTests.cpp
   :language: c++
   :start-after: //CONF-GET-STATUS-DATA-DEADLINE-MISSED
   :end-before: //!
   :dedent: 8

Sample Lost example
"""""""""""""""""""""""""""""""""""""""

.. literalinclude:: /code/StatisticsBackendTests.cpp
   :language: c++
   :start-after: //CONF-GET-STATUS-DATA-SAMPLE-LOST
   :end-before: //!
   :dedent: 8
