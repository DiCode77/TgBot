#include "parse.hpp"

namespace rq{
void from_json(const nlohmann::json &json, rq::TgFrom &from){
    from = {
        .id            = json.at("id").get<std::int64_t>(),
        .is_bot        = json.at("is_bot").get<bool>(),
        .first_name    = json.at("first_name").get<std::string>(),
        .user_name     = json.at("username").get<std::string>(),
        .language_code = json.at("language_code").get<std::string>()
    };
}

void from_json(const nlohmann::json &json, rq::TgChat &chat){
    chat = {
        .id            = json.at("id").get<std::int64_t>(),
        .first_name    = json.at("first_name").get<std::string>(),
        .user_name     = json.at("username").get<std::string>(),
        .type          = json.at("type").get<std::string>()
    };
}
};

rq::Parse::Parse() : m_status(rq::parse_status::none){
    this->m_key_result = {
        {
            "update_id", [](rq::TgUpdates &upd, const Json &obj){
                upd.update_id = {
                    obj.get<std::size_t>()
                };
            }
        },
        {
            "message_id", [](rq::TgUpdates &upd, const Json &obj){
                upd.message.message_id = {
                    obj.get<std::size_t>()
                };
            }
        },
        {
            "from", [this](rq::TgUpdates &upd, const Json &obj){
                if (!upd.message.from.has_value()){
                    upd.message.from.emplace();
                }
                
                upd.message.from.value() = obj.get<rq::TgFrom>();
            }
        },
        {
            "chat", [](rq::TgUpdates &upd, const Json &obj){
                if (!upd.message.chat.has_value()){
                    upd.message.chat.emplace();
                }
                
                upd.message.chat.value() = obj.get<rq::TgChat>();
            }
        },
        {
            "date", [](rq::TgUpdates &upd, const Json &obj){
                if (!upd.message.data.has_value()){
                    upd.message.data.emplace();
                }
                upd.message.data->date = obj.get<std::int64_t>();
            }
        },
        {
            "text", [](rq::TgUpdates &upd, const Json &obj){
                if (!upd.message.data.has_value()){
                    upd.message.data.emplace();
                }
                upd.message.data->text = obj.get<std::string>();
            }
        }
    };
}

void rq::Parse::ParseData(const std::string &str){
    if (!str.empty()){
        if (!this->m_json.empty()){
            this->m_json.clear();
        }
        try{
            this->m_json = Json::parse(str);
            this->set_status(rq::parse_status::ok);
        }catch (...){
            this->set_status(rq::parse_status::error_parse);
        }
    }else{
        this->set_status(rq::parse_status::error);
    }
}

std::expected<bool, rq::parse_status> rq::Parse::IsOk(const Json &json){
    if (this->get_status() == rq::parse_status::ok){
        if (this->m_json.contains("ok")){
            return this->m_json["ok"].get<bool>();
        }else{
            return std::unexpected(rq::parse_status::failed);
        }
    }
    return std::unexpected(this->get_status());
}

std::expected<rq::TgMe, rq::parse_status> rq::Parse::GetParseMe(){
    auto is_ok = this->IsOk(this->m_json);
    if (is_ok.has_value()){
        if (is_ok.value()){
            if (this->m_json.contains("result")){
                Json result = this->m_json["result"];
                return rq::TgMe{
                    .is_status = true,
                    .me = {
                        .is_ok      = true,
                        .id         = result.contains("id")         ? result["id"].get<std::size_t>()         : 0,
                        .is_bot     = result.contains("is_bot")     ? result["is_bot"].get<bool>()            : false,
                        .first_name = result.contains("first_name") ? result["first_name"].get<std::string>() : "unknown",
                        .user_name  = result.contains("username")   ? result["username"].get<std::string>()   : "unknown"
                    }
                };
            }else{
                return std::unexpected(rq::parse_status::failed);
            }
        }else{
            return rq::TgMe{
                .is_status = false,
                .error = {
                    .is_ok       = this->m_json.contains("ok")          ? this->m_json["ok"].get<bool>()                 : false,
                    .error_code  = this->m_json.contains("error_code")  ? this->m_json["error_code"].get<int>()          : -1,
                    .description = this->m_json.contains("description") ? this->m_json["description"].get<std::string>() : "unknown",
                }
            };
        }
    }
    return std::unexpected(is_ok.error());
}

std::expected<rq::Parse::UpdResult_t, rq::parse_status> rq::Parse::GetParseUpdates(){
    auto is_ok = this->IsOk(this->m_json);
    if (is_ok.has_value()){
        if (is_ok.value()){
            if (this->m_json.contains("result")){
                Json &result = this->m_json["result"];
                std::deque<rq::TgUpdates> deq_upd;
                std::ranges::for_each(result.begin(), result.end(), [&deq_upd, this](const Json &index){
                    rq::TgUpdates upd;
                    std::ranges::for_each(index.items(), [&](const ProxyIt_t &items){
                        if (items.value().is_object()){
                            std::ranges::for_each(items.value().items(), [&](const ProxyIt_t &mess_items){
                                if (this->m_key_result.contains(mess_items.key())){
                                    this->m_key_result.at(mess_items.key())(upd, mess_items.value());
                                }
                            });
                        }else{
                            if (this->m_key_result.contains(items.key())){
                                this->m_key_result.at(items.key())(upd, items.value());
                            }
                        }
                    });
                    deq_upd.emplace_back(upd);
                });
                return std::move(deq_upd);
            }else{
                return std::unexpected(rq::parse_status::failed);
            }
        }else{
            return UpdResult_t{
                std::unexpected(rq::TgError{
                    .is_ok = false
                })
            };
        }
    }
    return std::unexpected(is_ok.error());
}

void rq::Parse::set_status(const rq::parse_status &ps){
    this->m_status = ps;
}

rq::parse_status rq::Parse::get_status() const{
    return this->m_status;
}
