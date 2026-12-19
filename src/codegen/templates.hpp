/*
 * Copyright (c) 2026, Heng Yuan
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#pragma once

#include <nlohmann/json.hpp>
#include <string>

namespace cookcc::codegen
{
    using nlohmann::json;

    /**
     * Fills in one of the templates in src/codegen/templates, which are built into the tool.
     *
     * @param   name
     *          the file name without .inja.
     * @param   data
     *          the values that the template names.
     * @return  the text.
     * @throws  std::runtime_error
     *          if the template is wrong or names data that is missing, which is a bug in the tool.
     */
    std::string render (const std::string& name, const json& data);
}
