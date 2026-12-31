.. include:: ../exports/alias.include

.. _pro_topic_data_interaction:

Topic Data Interaction |Pro|
============================

*Fast DDS Statistics Backend* only observes a topic's data through |start_topic_spy-api| (see
:ref:`statistics_backend_topic_spy`), which reports every sample serialized as a JSON string. *Fast DDS
Statistics Backend Pro* adds the source timestamp and other metadata to the same JSON spy. It can also publish samples on a
topic, spy a topic without the cost of JSON serialization, and describe a topic's dynamic type as a JSON schema
that an application can use to build its own editor or field-mapping UI.

Topic spy with source timestamps
-----------------------------------

A second overload of |start_topic_spy-api| also reports the DDS sample's source timestamp, in nanoseconds since
epoch, alongside the same JSON-serialized data the single-argument overload provides:

.. literalinclude:: /code/StatisticsBackendProTests.cpp
    :language: c++
    :start-after: //CONF-PRO-TOPIC-SPY-TIMESTAMP-EXAMPLE
    :end-before: //!
    :dedent: 8

This overload also accepts an optional ``type_name``. When given, the type is resolved by that (already
discovered, or :ref:`registered <pro_type_registration>`) data type name instead. This allows a spy on a
user-chosen topic name whose type was never discovered.

.. note::

   Any sequence or array member with more than 256 elements is truncated in the serialized JSON and labeled as
   such. A sample containing a truncated collection is display-only: it
   cannot be round-tripped back through |publish_topic_sample-api| or any other JSON deserialization.

Topic spy with sample metadata
------------------------------

|start_topic_spy_with_metadata-api| delivers each sample as a |TopicSample-api|, which contains the JSON data and
information about its origin. It also accepts the optional ``type_name``, and it is stopped with |stop_topic_spy-api|:

.. literalinclude:: /code/StatisticsBackendProTests.cpp
    :language: c++
    :start-after: //CONF-PRO-TOPIC-SPY-METADATA-EXAMPLE
    :end-before: //!
    :dedent: 8

.. list-table::
    :header-rows: 1

    * - |TopicSample-api| field
      - Meaning
    * - ``json``
      - The sample, serialized as JSON.
    * - ``instance``
      - Instance handle of the sample, as 32 hexadecimal digits (see :ref:`pro_topic_instances`).
    * - ``source_timestamp_ns``, ``reception_timestamp_ns``
      - When the sample was written and received, in nanoseconds since epoch.
    * - ``writer_guid``
      - GUID of the DataWriter that sent the sample.
    * - ``identity_writer_guid``, ``sequence_number``
      - Original DataWriter and sequence number of the sample. In a forwarded sample, this DataWriter can be different
        from ``writer_guid``.
    * - ``partitions``
      - Partitions of the DataWriter that sent the sample. They are read when it is matched, so later changes are not
        shown until it matches again.
    * - ``collections_may_be_summarized``
      - Whether long collections may have been truncated in ``json``.

Some of this information may not be available. Check ``source_timestamp_known``, ``reception_timestamp_known``,
``identity_known`` and ``partitions_known`` before using the corresponding fields.

To receive only the samples of some instances of a keyed topic, see :ref:`pro_topic_instances_spy`.

.. _pro_topic_spy_qos:

Topic spy QoS
-------------

In *Fast DDS Statistics Backend Pro*, the DataReader of a spy requests the least demanding QoS, so it receives data from
all the DataWriters of the topic even if they use different QoS. As a consequence:

* It is best effort: samples that a lossy network drops are not repaired.
* It is volatile: samples published before the spy started are not received.

The exception is the ownership kind, because a DataReader only matches DataWriters of its same kind. If a topic has both,
the spy uses the kind of most of the DataWriters that are alive when it starts, and does not receive data from the others.

Publishing samples on a topic
-------------------------------

|start_topic_publisher-api| creates a user-data DataWriter for a given topic, using the dynamic type already
discovered on that topic. The DataWriter is created on the monitor's own spy participant and reused on
subsequent calls, so starting a publisher that is already active is a no-op:

.. literalinclude:: /code/StatisticsBackendProTests.cpp
    :language: c++
    :start-after: //CONF-PRO-TOPIC-PUBLISHER-EXAMPLE
    :end-before: //!
    :dedent: 8

* |publish_topic_sample-api| publishes a single sample from a JSON representation of the topic's dynamic data.
  The JSON string must match the dynamic type of the topic, in the same EPROSIMA JSON format that the spy
  serialization produces, so a sample captured from |start_topic_spy-api| can be replayed verbatim with
  |publish_topic_sample-api|.
* |stop_topic_publisher-api| tears down the DataWriter created by |start_topic_publisher-api|. It is idempotent:
  calling it when no publisher is active for the topic is safe.

An optional ``type_name`` parameter on |start_topic_publisher-api| resolves the dynamic type by that
(already-discovered, or :ref:`registered <pro_type_registration>`) type name instead. This lets the publisher be
created on an arbitrary, user-chosen topic name that need not have been discovered.

Raw topic spy
--------------

|start_topic_spy_raw-api| delivers a topic's fields directly as a |RawImageSample-api| value, bypassing JSON
serialization entirely. It is meant for high-throughput topics, most notably image and video streams, where
JSON serialization of a large byte buffer on every sample is a bottleneck.

.. literalinclude:: /code/StatisticsBackendProTests.cpp
    :language: c++
    :start-after: //CONF-PRO-TOPIC-SPY-RAW-EXAMPLE
    :end-before: //!
    :dedent: 8

|RawImageSample-api| carries the byte buffer plus whichever of ``width``, ``height``, ``step``, ``encoding`` and
``format`` the topic type actually provides; fields the type does not have stay at their zero/empty default. A
ROS 2 ``sensor_msgs::msg::CompressedImage`` publisher, for instance, only ever populates ``data`` and ``format``.

|stop_topic_spy_raw-api| stops a raw spy started with |start_topic_spy_raw-api|. It is idempotent: calling it
when no raw spy is active for the topic is safe.

Mapping a custom type onto RawImageSample
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

A second overload of |start_topic_spy_raw-api| takes a |RawImageFieldMap-api| so a topic whose type does not use
the canonical image member names (``data`` / ``width`` / ``height`` / ``step`` / ``encoding`` / ``format``) can
still be delivered as a |RawImageSample-api|. Each |RawImageFieldMap-api| slot holds a field path, or is left
empty to leave the corresponding |RawImageSample-api| field at its default. A field path is a list of member-name
segments from the type's root down to the target member, for example ``{"header", "payload"}`` for a nested
``header.payload`` field.

.. list-table::
    :header-rows: 1

    * - |RawImageFieldMap-api| slot
      - Meaning
    * - ``data``
      - Byte buffer field path. Required for every mode.
    * - ``width`` / ``height`` / ``step``
      - Integer field paths (raw pixel-buffer mode). ``step`` is optional.
    * - ``encoding``
      - String or enum field path naming the pixel encoding (raw pixel-buffer mode).
    * - ``format``
      - String field path naming the codec (compressed-image modes).

Each slot also has a corresponding ``_const`` field (``width_const``, ``height_const``, ``step_const``,
``encoding_const``, ``format_const``); when set, a constant takes precedence over the field path for that slot,
for a type that has no suitable field to map at all. A path segment is normally a member name, but a decimal
integer segment is also supported, to address a sequence or array element by index.

Topic type schema
-------------------

|get_topic_type_schema-api| returns a JSON description of a topic's dynamic type, suitable for building a form
or a field-mapping editor such as the one described above, in the shape:

.. code-block:: json

    {
      "name": "<topic type name>",
      "kind": "struct",
      "members": [
        { "name": "<field name>", "kind": "<int32|uint32|...|struct|sequence|array|string|unsupported>",
          "path": "<dotted path>", "supported": true, "members": [], "element": {} }
      ]
    }

Some nodes have additional fields:

* ``is_key`` is ``true`` in the members that are part of the key of the topic.
* ``bound`` is a list with the maximum length of a bounded string, sequence or map, or the dimensions of an array.
* ``key`` is the schema of the keys of a map, whose values are described by ``element``.

By default, when the discovery-built type is missing nested enum or bitmask metadata, the type is re-parsed
from its stored IDL to recover it. This is needed for a full type view, though it can log a recoverable parser
error for a type whose serialized IDL cannot be round-tripped. Pass ``reparse_idl=false`` to skip this and avoid
that noise when only the top-level field kinds are needed, for example for a quick feasibility check.

|get_topic_type_schema_by_type_name-api| is the same, but resolved directly by type name from the database
instead of by ``(monitor_id, topic_name)``. It needs no live monitor or discovery-populated context, so unlike
|get_topic_type_schema-api| it also works for a topic that never went through DDS discovery, most notably every
topic loaded from an offline recording.

If the same type name has a different definition in each domain (see :ref:`pro_type_registration_scope`), use the
overload that also takes the identifier of a monitor. It returns the schema of the definition used in that domain.
