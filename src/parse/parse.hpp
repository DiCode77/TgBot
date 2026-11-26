//
//  parse.cpp
//  TgBot
//
//  Created by DiCode77.
//

#ifndef PARSE_HEADER
#define PARSE_HEADER

#include <expected>
#include <unordered_map>
#include <nlohmann/json.hpp>

#include "structs.hpp"

namespace rq{

enum class parse_status{
    none,
    ok,
    failed,
    error,
    error_parse
};

struct tg_status{
    bool        status     = false;
    std::size_t error_code = 0;
    std::string description;
};

class Parse{
    using Json        = nlohmann::json;
    using Json_t      = Json::basic_json::value_type;
    using UpdResult_t = std::expected<std::deque<rq::TgUpdates>, rq::TgError>;
    using ProxyIt_t   = nlohmann::detail::iteration_proxy_value<nlohmann::detail::iter_impl<const nlohmann::basic_json<>>>;
    
    Json  m_json;
    rq::parse_status m_status;
    
    std::unordered_map<std::string, std::function<void(rq::TgUpdates&, const Json&)>> m_key_result;
public:
    Parse();
    
    Parse(const std::string &str) : Parse(){
        this->ParseData(str);
    }
    
    void ParseData(const std::string &str);
    std::expected<bool, rq::parse_status> IsOk(const Json &json);
    std::expected<rq::TgMe, rq::parse_status> GetParseMe();
    std::expected<UpdResult_t, rq::parse_status> GetParseUpdates();
private:
    void set_status(const rq::parse_status &ps);
    rq::parse_status get_status() const;
};
};

#endif
