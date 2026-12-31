.. include:: ../exports/alias.include

.. _pro_recording:

Recording User Data |Pro|
=========================

*Fast DDS Statistics Backend Pro* can record the user data of a monitored domain to MCAP files, SQLite files, or
both at the same time. The files are compatible with *eProsima DDS Recorder*, so they can be replayed with
*DDS Replayer*.

.. literalinclude:: /code/StatisticsBackendProTests.cpp
    :language: c++
    :start-after: //CONF-PRO-RECORDING-EXAMPLE
    :end-before: //!
    :dedent: 8

* |start_recording-api| starts recording a monitor with a given |RecordingConfig-api|.
* |stop_recording-api| writes the pending samples, closes the files, and returns the final |RecordingStatus-api|.
  It does nothing if the monitor is not being recorded.
* |get_recording_status-api| returns the status of the current recording of a monitor, or of its last one.

|start_recording-api| throws |BadParameter-api| if the monitor is unknown or the configuration is invalid,
|PreconditionNotMet-api| if the monitor is already being recorded, and |Error-api| if the files cannot be created or
there is not enough free disk space.

.. note::

   Recording uses the same QoS as the :ref:`topic spy <pro_topic_spy_qos>`: best effort and volatile. Samples that a
   lossy network drops are not repaired, and samples published before the recording started are not received.

Choosing the topics to record
-----------------------------

``RecordingConfig::topic_scope`` is a |RecordingTopicScope-api| with three options that can be combined. At least one
of them must select something.

.. list-table::
    :header-rows: 1
    :widths: 20 15 65

    * - Field
      - Default
      - Topics recorded
    * - ``spied_topics``
      - ``true``
      - The topics that the application is spying, while they are spied. A topic with only
        :ref:`some of its instances spied <pro_topic_instances_spy>` is recorded whole.
    * - ``all_topics``
      - ``false``
      - Every user topic of the domain, including those discovered during the recording. DDS, ROS 2 and monitor
        internal topics are excluded.
    * - ``topics``
      - Empty
      - The topics with these names, including those discovered during the recording.

The recording subscribes by itself to the topics selected with ``all_topics`` and ``topics``, so they do not need to be
spied. With the default scope, only spied topics are recorded: if nothing is spied, no samples are written.

By default the files also describe every discovered user topic and its type, even those without samples. Set
``describe_all_topics`` to ``false`` to describe only the topics in the scope.

Output files
------------

The files are named ``<output_base>_domain<N>.mcap`` and ``<output_base>_domain<N>.db``. Set
``append_domain_suffix`` to ``false`` to leave out the domain. If a file with that name already exists, a numeric
suffix is added (``_2``, ``_3``...), so an earlier recording is never overwritten.

While the recording is in progress, each file has the extra extension ``.tmp~``. It gets its final name when the
recording stops. ``RecordingStatus::output_files`` always contains the final paths.

Configuration
-------------

The defaults of |RecordingConfig-api| match those of *DDS Recorder*. Only ``output_base`` is mandatory.

.. list-table::
    :header-rows: 1
    :widths: 30 20 50

    * - Field
      - Default
      - Meaning
    * - ``output_base``
      - Empty
      - Output path, without extension.
    * - ``append_domain_suffix``
      - ``true``
      - Add ``_domain<N>`` to the name of the files.
    * - ``format``
      - ``MCAP``
      - ``MCAP``, ``SQLITE`` or ``BOTH``.
    * - ``mcap_compression``
      - ``ZSTD``
      - ``NONE``, ``LZ4`` or ``ZSTD``.
    * - ``mcap_compression_level``
      - ``DEFAULT``
      - From ``FASTEST`` to ``SLOWEST``.
    * - ``mcap_force_compression``
      - ``false``
      - Compress every chunk, even when that does not reduce its size.
    * - ``mcap_max_file_size``
      - ``0`` (unlimited)
      - Maximum size of the MCAP file, in bytes. At least 2056 if set.
    * - ``sql_max_file_size``
      - ``0`` (unlimited)
      - Maximum size of the SQLite file, in bytes. At least 33672 if set.
    * - ``mcap_size_tolerance``, ``sql_size_tolerance``
      - 1 MiB
      - Bytes written between two checks of the actual size of the file. Lower values are raised to 1 MiB.
    * - ``sql_data_format``
      - ``BOTH``
      - How SQLite stores each sample: ``CDR``, ``JSON`` or ``BOTH``.
    * - ``safety_margin``
      - 10 MiB
      - Free disk space to keep in the output folder. A recording does not start with less, and stops when the free
        space falls below it. Lower values are raised to 10 MiB.
    * - ``ros2_types``
      - ``false``
      - Demangle ROS 2 topic and type names.
    * - ``record_types``
      - ``true``
      - Store the type information of the recorded topics.
    * - ``describe_all_topics``
      - ``true``
      - Describe every discovered user topic, not only those in the scope.
    * - ``buffer_size``
      - ``100``
      - Samples buffered before they are written to disk.
    * - ``log_publish_time``
      - ``false``
      - Use the source timestamp as the MCAP log time.
    * - ``max_pending_bytes``
      - 512 MiB
      - Memory for the samples waiting to be written. Samples above it are dropped.
    * - ``version_release``, ``version_commit``
      - Empty
      - Values of the ``release`` and ``commit`` entries of the MCAP ``version`` metadata.

Checking a recording
--------------------

|RecordingStatus-api| reports the state of a recording: whether it is ``active``, the ``output_files``, the
``samples_recorded``, the ``samples_dropped`` because the writer could not keep up or failed, the number of
``topics`` with at least one sample, the ``start_time_ns``, and the last ``error``.

A recording stops writing samples by itself when a file reaches its maximum size, when the free disk space falls below
``safety_margin``, or when writing a file fails. ``limit_reached`` is then ``true`` and ``stop_reason`` says why. The
application must still call |stop_recording-api| to close the files:

.. literalinclude:: /code/StatisticsBackendProTests.cpp
    :language: c++
    :start-after: //CONF-PRO-RECORDING-STATUS-EXAMPLE
    :end-before: //!
    :dedent: 8

Stopping or clearing a monitor also stops its recording. After that |get_recording_status-api| no longer reports it, so
|stop_monitor-api| and |clear_monitor-api| have an overload with a |RecordingStatus-api| output parameter that receives
the final status.

Recording several domains in the same files
-------------------------------------------

Each monitor created with |init_monitor-api| watches one domain. To record several domains in the same files, pass their
monitors to the second overload of |start_recording-api|, each with its own |RecordingTopicScope-api|
(``RecordingConfig::topic_scope`` is not used):

.. literalinclude:: /code/StatisticsBackendProTests.cpp
    :language: c++
    :start-after: //CONF-PRO-RECORDING-SEVERAL-MONITORS-EXAMPLE
    :end-before: //!
    :dedent: 8

* |join_recording-api| adds the monitor of another domain to a recording in progress.
* |stop_recording-api| takes the monitor of one domain out of the recording. The files are closed when the last one
  leaves, so until then the returned status is still ``active``.
* The names of the files have no domain suffix.

.. warning::

   *DDS Recorder* files do not store the domain. Topics with the same name in several domains are recorded as a single
   topic, with the QoS of the first domain and the partitions of the endpoints of all of them.

   A type name is also described only once, with the definition of the first domain that has one. Call
   |get_types_defined_differently-api| before recording to know which type names the domains decode with different
   definitions.
