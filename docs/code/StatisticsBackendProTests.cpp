// Copyright 2026 Proyectos y Sistemas de Mantenimiento SL (eProsima).
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

// Snippets for the Fast DDS Statistics Backend Pro documentation pages.
// These use Pro-only API that is not available in this repository, so this file is NOT compiled
// by the documentation tests (see docs/test/CMakeLists.txt).

#include <fastdds_statistics_backend/license/LicenseCheck.hpp>
#include <fastdds_statistics_backend/listener/DomainListener.hpp>
#include <fastdds_statistics_backend/StatisticsBackend.hpp>
#include <fastdds_statistics_backend/types/AlertRules.hpp>
#include <fastdds_statistics_backend/types/EntityId.hpp>
#include <fastdds_statistics_backend/types/InstanceQuery.hpp>
#include <fastdds_statistics_backend/types/InstancesCsv.hpp>
#include <fastdds_statistics_backend/types/RecordedInstances.hpp>
#include <fastdds_statistics_backend/types/Recording.hpp>
#include <fastdds_statistics_backend/types/TopicSample.hpp>
#include <fastdds_statistics_backend/types/types.hpp>

#include <chrono>
#include <cstdint>
#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <vector>

using namespace eprosima::statistics_backend;

void statistics_control_examples()
{
    EntityId monitor_id;
    {
        //CONF-PRO-STATISTICS-READERS-EXAMPLE
        StatisticsBackend::enable_statistics_reader(monitor_id, "_fastdds_statistics_publication_throughput");
        auto active = StatisticsBackend::get_enabled_statistics_readers(monitor_id);
        // ...
        StatisticsBackend::disable_statistics_reader(monitor_id, "_fastdds_statistics_publication_throughput");
        //!--
    }
    {
        std::vector<EntityId> source_ids;
        std::vector<EntityId> target_ids;
        std::vector<EntityId> entity_ids;
        Timestamp t_from;
        Timestamp t_to;

        //CONF-PRO-GET-DATA-MULTIPLE-STATISTICS-EXAMPLE
        // Aggregated (source, target) overload:
        std::map<StatisticKind, std::vector<StatisticsData>> by_kind = StatisticsBackend::get_data(
            DataKind::FASTDDS_LATENCY,
            source_ids, target_ids,
            /* bins */ 0,
            t_from, t_to,
            {StatisticKind::MEAN, StatisticKind::MAX, StatisticKind::MIN});

        // Single-entity overload:
        std::map<StatisticKind, std::vector<StatisticsData>> by_kind_single = StatisticsBackend::get_data(
            DataKind::PUBLICATION_THROUGHPUT,
            entity_ids,
            /* bins */ 0,
            t_from, t_to,
            std::vector<StatisticKind>{StatisticKind::MEAN, StatisticKind::MAX});
        //!--
    }
}

void type_registration_examples()
{
    std::string idl_text;
    {
        //CONF-PRO-REGISTER-TYPE-EXAMPLE
        std::string error_message;
        auto status = eprosima::statistics_backend::StatisticsBackend::register_type(
            "ShapeType",        // type_name
            idl_text,           // idl
            error_message,
            {},                 // aux_files
            "");                // struct_name
        //!--
    }
    {
        //CONF-PRO-REGISTER-TYPE-SCOPE-EXAMPLE
        StatisticsBackend::TypeRegistration registration;
        registration.type_name = "ShapeType";
        registration.idl = idl_text;
        // Only for domains 0 and 5, whether or not they are monitored now
        registration.scope.all_domains = false;
        registration.scope.domains = {"0", "5"};

        StatisticsBackend::TypeRegistrationResult result = StatisticsBackend::register_type(registration);
        if (result.status == StatisticsBackend::RegisterTypeStatus::ALREADY_EXISTS)
        {
            // result.conflicting_domains lists the domains that hold another definition.
            // Set replace_existing to replace it there.
            registration.replace_existing = true;
            result = StatisticsBackend::register_type(registration);
        }
        //!--
    }
    {
        //CONF-PRO-REGISTER-IDL-DIRECTORY-EXAMPLE
        // Path of each file, relative to the directory, and its content
        std::map<std::string, std::string> files = {
            {"common/Header.idl", "struct Header { unsigned long seq; };"},
            {"Pose.idl", "#include \"common/Header.idl\"\nstruct Pose { Header header; double x; double y; };"}
        };

        StatisticsBackend::IdlDirectoryReport report = StatisticsBackend::register_idl_directory(files);
        for (const auto& file : report.files)
        {
            if (!file.loaded)
            {
                std::cerr << file.path << " skipped: " << file.message << std::endl;
            }
        }
        for (const auto& type : report.types)
        {
            if (type.status != StatisticsBackend::IdlDirectoryTypeStatus::REGISTERED)
            {
                std::cerr << type.type_name << " not registered: " << type.message << std::endl;
            }
        }
        //!--
    }
    {
        //CONF-PRO-UNREGISTER-TYPE-EXAMPLE
        StatisticsBackend::TypeScope scope;
        scope.all_domains = false;
        scope.domains = {"5"};

        StatisticsBackend::UnregisterTypeResult result = StatisticsBackend::unregister_type("ShapeType", scope);
        for (const auto& domain : result.domains)
        {
            // domain.outcome says what happened there, domain.released which spies and publishers were stopped
        }
        //!--
    }
    {
        //CONF-PRO-TYPE-CONFLICTS-EXAMPLE
        for (const auto& conflict : StatisticsBackend::get_type_definition_conflicts())
        {
            std::cout << conflict.type_name << " on domain " << conflict.domain << std::endl
                      << "In use: " << conflict.in_use_idl << std::endl
                      << "Other: " << conflict.other_idl << std::endl;

            // Keep the definition in use: the conflict is settled and no longer listed
            StatisticsBackend::dismiss_type_definition_conflict(
                conflict.type_name, conflict.domain, conflict.definition_id);
        }
        //!--
    }
}

void topic_data_interaction_examples()
{
    EntityId monitor_id;
    std::string json_sample;
    {
        //CONF-PRO-TOPIC-SPY-TIMESTAMP-EXAMPLE
        StatisticsBackend::start_topic_spy(monitor_id, "Square",
                [](const std::string& data, std::int64_t source_timestamp_ns)
                {
                    // data, source_timestamp_ns
                });
        // ...
        StatisticsBackend::stop_topic_spy(monitor_id, "Square");
        //!--
    }
    {
        //CONF-PRO-TOPIC-SPY-METADATA-EXAMPLE
        StatisticsBackend::start_topic_spy_with_metadata(monitor_id, "Square",
                [](const TopicSample& sample)
                {
                    if (sample.reception_timestamp_known)
                    {
                        std::cout << sample.reception_timestamp_ns << " ";
                    }
                    std::cout << sample.writer_guid << ": " << sample.json << std::endl;
                });
        // ...
        StatisticsBackend::stop_topic_spy(monitor_id, "Square");
        //!--
    }
    {
        //CONF-PRO-TOPIC-PUBLISHER-EXAMPLE
        StatisticsBackend::start_topic_publisher(monitor_id, "Square");
        StatisticsBackend::publish_topic_sample(monitor_id, "Square", json_sample);
        // ...
        StatisticsBackend::stop_topic_publisher(monitor_id, "Square");
        //!--
    }
    {
        //CONF-PRO-TOPIC-SPY-RAW-EXAMPLE
        StatisticsBackend::start_topic_spy_raw(monitor_id, "CameraFeed",
                [](const RawImageSample& sample)
                {
                    // sample.data, sample.width, sample.height, sample.step, sample.encoding, sample.format
                });
        // ...
        StatisticsBackend::stop_topic_spy_raw(monitor_id, "CameraFeed");
        //!--
    }
}

void licensing_and_safety_examples()
{
    DomainId domain_id = 0;
    {
        //CONF-PRO-CHECK-LICENSE-EXAMPLE
        if (!eprosima::statistics_backend::check_license())
        {
            // No valid Fast DDS Pro or Safe DDS license was found.
        }
        //!--
    }
    {
        //CONF-PRO-LICENSE-INFO-EXAMPLE
        eprosima::statistics_backend::LicenseInfo info = eprosima::statistics_backend::get_license_info();
        if (info.found)
        {
            std::cout << info.product << " license of " << info.holder
                      << ", valid until " << info.expires_at << std::endl;
        }
        //!--
    }
    {
        //CONF-PRO-HAS-PROXY-PARTICIPANTS-EXAMPLE
        if (eprosima::statistics_backend::StatisticsBackend::has_proxy_participants(domain_id))
        {
            // At least one PROXY or INFERRED participant exists in this domain.
        }
        //!--
    }
}

void recording_examples()
{
    EntityId monitor_id;
    EntityId other_monitor_id;
    {
        //CONF-PRO-RECORDING-EXAMPLE
        RecordingConfig config;
        config.output_base = "/tmp/robot_run";
        config.format = RecordingFormat::BOTH;
        // Record every user topic of the domain, not only the ones being spied
        config.topic_scope.all_topics = true;

        // Writes /tmp/robot_run_domain<N>.mcap and /tmp/robot_run_domain<N>.db
        StatisticsBackend::start_recording(monitor_id, config);
        // ...
        RecordingStatus status = StatisticsBackend::stop_recording(monitor_id);
        std::cout << status.samples_recorded << " samples recorded, "
                  << status.samples_dropped << " dropped" << std::endl;
        //!--
    }
    {
        //CONF-PRO-RECORDING-STATUS-EXAMPLE
        RecordingStatus status = StatisticsBackend::get_recording_status(monitor_id);
        if (status.limit_reached)
        {
            // Nothing else is written: close the files
            std::cerr << "Recording ended: " << status.stop_reason << std::endl;
            StatisticsBackend::stop_recording(monitor_id);
        }
        //!--
    }
    {
        //CONF-PRO-RECORDING-SEVERAL-MONITORS-EXAMPLE
        RecordingTopicScope all_topics;
        all_topics.all_topics = true;

        RecordingTopicScope only_square;
        only_square.spied_topics = false;
        only_square.topics = {"Square"};

        RecordingConfig config;
        config.output_base = "/tmp/two_domains";

        StatisticsBackend::start_recording({{monitor_id, all_topics}, {other_monitor_id, only_square}}, config);
        // ...
        StatisticsBackend::stop_recording(monitor_id);
        // The last monitor to leave closes the files
        StatisticsBackend::stop_recording(other_monitor_id);
        //!--
    }
}

//CONF-PRO-ALERTS-LISTENER-EXAMPLE
class AlertsListener : public DomainListener
{
public:

    void on_alerts_changed(
            EntityId domain_id,
            const std::vector<alerts::Change>& changes) override
    {
        for (const alerts::Change& change : changes)
        {
            std::cout << alerts::to_string(change.kind) << ": " << change.alert.rule_name
                      << " (" << change.alert.occurrences << " occurrences)" << std::endl;
        }
    }

};
//!--

void alert_examples()
{
    EntityId monitor_id;
    {
        //CONF-PRO-ALERT-RULE-STATISTIC-EXAMPLE
        // The statistic must be collected for the rule to have values
        StatisticsBackend::enable_statistics_reader(monitor_id, "_fastdds_statistics_history2history_latency");

        alerts::Rule rule;
        rule.name = "High latency";
        rule.severity = alerts::Severity::ERROR;
        rule.source = alerts::Source::STATISTIC;
        rule.data_kind = DataKind::FASTDDS_LATENCY;
        rule.topics = {"Square"};
        rule.condition = alerts::Condition::THRESHOLD;
        rule.comparison = alerts::Comparison::GREATER;
        rule.threshold = 500.0;                         // Microseconds
        rule.has_clear_threshold = true;
        rule.clear_threshold = 400.0;                   // Clears only below this value
        rule.hold_for = std::chrono::seconds(2);        // Raised after 2 s over the threshold

        alerts::RuleId rule_id = StatisticsBackend::add_alert_rule(rule);
        //!--
        static_cast<void>(rule_id);
    }
    {
        //CONF-PRO-ALERT-RULE-TOPIC-EXAMPLE
        // One alert per instance whose x goes over 200
        alerts::Rule field_rule;
        field_rule.name = "Shape out of bounds";
        field_rule.source = alerts::Source::TOPIC_FIELD;
        field_rule.topics = {"Square"};
        field_rule.field_path = "x";
        field_rule.condition = alerts::Condition::THRESHOLD;
        field_rule.threshold = 200.0;
        field_rule.split_by = alerts::SplitBy::INSTANCE;
        StatisticsBackend::add_alert_rule(field_rule);

        // No sample for 5 seconds
        alerts::Rule silence_rule;
        silence_rule.name = "Square is silent";
        silence_rule.source = alerts::Source::TOPIC;
        silence_rule.topics = {"Square"};
        silence_rule.condition = alerts::Condition::NO_SAMPLE;
        silence_rule.threshold = 5.0;
        silence_rule.split_by = alerts::SplitBy::NONE;
        StatisticsBackend::add_alert_rule(silence_rule);
        //!--
    }
    {
        //CONF-PRO-ALERT-QUERY-EXAMPLE
        alerts::Filter filter;
        filter.states = {alerts::State::FIRING};
        filter.severities = {alerts::Severity::ERROR, alerts::Severity::CRITICAL};

        for (const alerts::Alert& alert : StatisticsBackend::query_alerts(filter))
        {
            std::cout << alert.rule_name << " on " << alert.entity_name << ": "
                      << alert.last_value.to_string() << std::endl;

            // Keep counting, without notifying
            StatisticsBackend::acknowledge_alert(alert.id, "Known issue", "operator");
        }
        //!--
    }
    {
        alerts::RuleId rule_id = 0;
        //CONF-PRO-ALERT-MUTE-EXAMPLE
        alerts::MuteTarget target;
        target.kind = alerts::MuteTarget::Kind::RULE;
        target.rule = rule_id;
        StatisticsBackend::mute_alerts(target, std::chrono::system_clock::now() + std::chrono::hours(1));
        //!--
    }
    {
        alerts::Rule rule;
        //CONF-PRO-ALERT-SCRIPT-EXAMPLE
        NotifierId notifier = StatisticsBackend::add_alert_script_notifier("/opt/monitoring/notify.sh");
        if (notifier != INVALID_NOTIFIER_ID)
        {
            rule.notifiers.push_back(notifier);
            rule.notify_every = std::chrono::minutes(5);
            StatisticsBackend::add_alert_rule(rule);
        }
        //!--
    }
}

void topic_instances_examples()
{
    EntityId monitor_id;
    {
        //CONF-PRO-GET-INSTANCES-EXAMPLE
        // The topic must be spied (or recorded) for its instances to be known
        StatisticsBackend::start_topic_spy_with_metadata(monitor_id, "Square", [](const TopicSample&)
                {
                });
        // ...
        InstanceQuery query;
        query.limit = 50;
        query.state = "alive";
        query.sort_by = "samples";
        query.sort_descending = true;

        std::string reply = StatisticsBackend::get_topic_instances(monitor_id, "Square", query);
        //!--
    }
    {
        //CONF-PRO-INSTANCES-SNAPSHOT-EXAMPLE
        InstanceQuery query;
        query.limit = 1000;
        // Every window is taken from the list the first query found
        query.snapshot = std::make_shared<InstanceSnapshot>();

        std::string first = StatisticsBackend::get_topic_instances(monitor_id, "Square", query);
        query.offset += query.limit;
        std::string second = StatisticsBackend::get_topic_instances(monitor_id, "Square", query);
        //!--
    }
    {
        //CONF-PRO-SPY-INSTANCES-EXAMPLE
        const std::vector<std::string> keys = {"{\"color\":\"BLUE\"}", "{\"color\":\"RED\"}"};

        const std::string error = StatisticsBackend::get_topic_instance_key_error(monitor_id, "Square", keys);
        if (error.empty())
        {
            std::uint64_t spy_id = StatisticsBackend::start_topic_spy_instances(monitor_id, "Square", keys,
                            [](const TopicSample& sample)
                            {
                                // Only samples of the blue and red instances
                            });
            // ...
            StatisticsBackend::stop_topic_spy_instances(monitor_id, spy_id);
        }
        //!--
    }
    {
        //CONF-PRO-EXPORT-INSTANCES-EXAMPLE
        InstanceQuery query;
        query.state = "disposed";

        InstancesCsvResult result = export_instances_csv("/tmp/disposed.csv", query,
                        [&](const InstanceQuery& window)
                        {
                            return StatisticsBackend::get_topic_instances(monitor_id, "Square", window);
                        },
                        nullptr);
        if (result.status == InstancesCsvResult::Status::OK)
        {
            std::cout << result.count << " instances exported" << std::endl;
        }
        //!--
    }
}
