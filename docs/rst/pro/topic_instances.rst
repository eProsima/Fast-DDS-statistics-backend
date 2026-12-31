.. include:: ../exports/alias.include

.. _pro_topic_instances:

Topic Instances |Pro|
=====================

The *instances* of a keyed topic are the distinct values of its key (the members marked with ``@key`` in the type). For
example, each value of ``color`` is an instance of a topic of type ``ShapeType``. *Fast DDS Statistics Backend Pro* can
list the instances of a topic, spy only some of them, and export them to a CSV file. A topic without key has a single
instance with an empty key.

Listing the instances of a topic
--------------------------------

|get_topic_instances-api| returns the instances of a topic as JSON:

.. literalinclude:: /code/StatisticsBackendProTests.cpp
    :language: c++
    :start-after: //CONF-PRO-GET-INSTANCES-EXAMPLE
    :end-before: //!
    :dedent: 8

.. important::

   The backend learns the instances from the samples it receives, so the topic must be spied or
   :ref:`recorded <pro_recording>`. Instances seen before that are not known. If the topic has no reader, ``spying`` is
   ``false`` in the reply and there are no instances. The reply is an empty string if the type of the topic is not known.

.. code-block:: json

    {
      "topic": "Square",
      "tag": "",
      "key_fields": ["color"],
      "spying": true,
      "total": 3,
      "matching": 2,
      "counts": { "alive": 2, "disposed": 1, "no_writers": 0 },
      "dropped": 0,
      "offset": 0,
      "instances": [
        {
          "instance_handle": "<32 hexadecimal digits>",
          "key": { "color": "BLUE" },
          "key_json": "{\"color\":\"BLUE\"}",
          "state": "alive",
          "samples": 120,
          "last_reception_ns": 1700000000000000000,
          "owner_writer": "<GUID of the writer of the last sample>"
        }
      ]
    }

* ``total`` counts every instance seen, and ``matching`` those that pass the filter of the query.
* ``state`` is ``alive``, ``disposed``, or ``no_writers`` when all the writers of the instance unregistered it. The
  instance stays in the list in any of these states.
* ``samples`` counts the samples received since the instance was first seen.
* ``key_json`` is the exact text that identifies the instance in the other functions of this page.

The last sample of an instance is not part of the reply. To get it, use |start_topic_spy_with_metadata-api|: the
``instance`` field of each |TopicSample-api| is the ``instance_handle`` of this list.

The backend keeps up to 2,000,000 instances of each topic, at a cost of about 350 bytes each. Samples of the instances
that do not fit are counted in ``dropped``.

Filtering, ordering and paging
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

A topic can have a very large number of instances, so |InstanceQuery-api| asks only for a window of them:

.. list-table::
    :header-rows: 1
    :widths: 25 75

    * - Field
      - Meaning
    * - ``offset``, ``limit``
      - The window to return. ``limit`` is 100 by default. Do not ask for more than 5000 at once. With 0, only the totals
        and the key fields are returned.
    * - ``state``
      - Only instances in this state.
    * - ``text``
      - Only instances whose key contains this text, ignoring case.
    * - ``field``
      - The key field where ``text`` is searched, or ``InstanceQuery::writer_field`` to search the GUID of the writer.
        Empty searches in all the key fields.
    * - ``keys``
      - Only instances with one of these keys, each written as its ``key_json``.
    * - ``sort_by``
      - ``state``, ``samples``, ``update`` (time of the last sample), ``writer`` or ``key``. Empty keeps the order in
        which the instances were first seen.
    * - ``sort_field``
      - The key field to order by when ``sort_by`` is ``key``. Empty orders by the whole key.
    * - ``sort_descending``
      - Largest first.
    * - ``snapshot``
      - See below.
    * - ``tag``
      - A text that is returned in the reply, to match it with its query.

A window without filter or order is fast whatever the number of instances. A filter or an order must look at all of
them.

If the topic changes between two queries, an instance can appear in two windows, or in none. To avoid it, share an
|InstanceSnapshot-api| between the queries. The first query fills it, and the rest take their window from the same list,
with the current values of each instance:

.. literalinclude:: /code/StatisticsBackendProTests.cpp
    :language: c++
    :start-after: //CONF-PRO-INSTANCES-SNAPSHOT-EXAMPLE
    :end-before: //!
    :dedent: 8

.. _pro_topic_instances_spy:

Spying some instances
---------------------

|start_topic_spy_instances-api| spies only the instances whose keys are given. It creates a new DataReader with a content
filter, so the application does not receive the samples of other instances. Other spies of the topic are not affected.

.. literalinclude:: /code/StatisticsBackendProTests.cpp
    :language: c++
    :start-after: //CONF-PRO-SPY-INSTANCES-EXAMPLE
    :end-before: //!
    :dedent: 8

It returns an identifier, needed to stop the spy with |stop_topic_spy_instances-api|. Several of these spies can be active
on the same topic. It throws |BadParameter-api| if the monitor does not exist, or if the list of keys is empty or has an
invalid key, and |Error-api| if the type of the topic is unknown or the DataReader cannot be created.

A valid key has all the key members of the type and nothing else. These functions help to build and check one:

* |get_topic_instance_key_error-api| returns why the first invalid key of a list is not valid, or an empty string. It is
  also empty if the keys cannot be checked, because the monitor does not exist or the type is not known yet.
* |get_instance_key_error-api| does the same for one key and a given ``DynamicType``.
* |get_type_key_schema-api| returns the key members of a ``DynamicType`` as a JSON object. A member is ``true`` if its
  whole value is part of the key, or a nested object if only some of its own members are.

.. note::

   The keys do not need to exist yet: a spy can wait for an instance that has not been published.

Exporting the instances
-----------------------

|export_instances_csv-api| writes to a CSV file all the instances that match a query, with one row for each. It is a free
function, declared in ``types/InstancesCsv.hpp``. It asks for the instances page by page through a callback:

.. literalinclude:: /code/StatisticsBackendProTests.cpp
    :language: c++
    :start-after: //CONF-PRO-EXPORT-INSTANCES-EXAMPLE
    :end-before: //!
    :dedent: 8

The callback must pass on the query it receives, including its ``snapshot``. The window of the initial query is ignored.
The last parameter is an optional ``std::atomic<bool>`` that cancels the export when it is set.

The file is written whole or not at all, and it replaces an existing one. The ``status`` of the |InstancesCsvResult-api|
is ``OK``, ``CANNOT_WRITE`` (``detail`` says why), ``UNKNOWN_TOPIC``, ``CANCELLED``, or ``INCOMPLETE`` if the reader of
the topic was stopped or created again during the export.

Instances of a recording
------------------------

|RecordedInstances-api|, declared in ``types/RecordedInstances.hpp``, finds the instances in the samples of a recording
that the application has loaded:

* ``RecordedInstances::build()`` takes the samples, the key schema of the type and a time range.
* ``reply()`` answers an |InstanceQuery-api| with the same JSON as |get_topic_instances-api|, so the same code can show
  both. The state of the instances is always ``unknown``, because a recording does not store it.
* ``positions()`` returns which samples belong to an instance.

An object of this class does not change once it is built, so several threads can query it.
