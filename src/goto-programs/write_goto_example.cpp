#include <goto-programs/write_goto_binary.h>
#include <goto-programs/read_goto_binary.h>
#include <goto-programs/goto_model.h>
#include <goto-programs/show_goto_functions.h>
#include <goto-programs/show_symbol_table.h>
#include <goto-programs/goto_functions.h>
#include <json-symtab-language/json_symbol_table.h>
#include <json-symtab-language/json_symtab_language.h>
#include <json/json_parser.h>
#include <util/json.h>
#include <util/json_irep.h>
#include <util/std_expr.h>
#include <langapi/mode.h>
#include <ansi-c/ansi_c_language.h>
// #include <ansi-c/goto-conversion/goto_convert.h>
// #include <langapi/language_file.h>
#include <util/message.h>
#include <util/cout_message.h>
#include <util/ui_message.h>
#include <util/cmdline.h>
#include <util/config.h>
#include <fstream>
#include <iostream>

#include <util/cmdline.h>
#include <util/json_stream.h>
#include <util/message.h>
#include <util/symbol_table.h>
#include <util/ui_message.h>

// #include <testing-utils/get_goto_model_from_c.h>
// #include <testing-utils/message.h>
// #include <testing-utils/use_catch.h>

#include <iosfwd>

// Function to parse JSON goto functions and convert to goto_functionst
bool parse_json_goto_functions(
    const std::string &filename,
    goto_functionst &goto_functions,
    message_handlert &message_handler)
{
    try {
        // Read JSON file
        std::ifstream json_file(filename);
        if (!json_file.is_open()) {
            std::cout << "\nCould not open " << filename << std::endl;
            return false;
        }
        
        // Parse JSON
        jsont json_result;
        json_file.close();
        
        if (parse_json(filename, message_handler, json_result)) {
            std::cout << "\nFailed to parse JSON file" << std::endl;
            return false;
        }
        
        if (!json_result.is_object()) {
            std::cout << "\nInvalid JSON format - expected object" << std::endl;
            return false;
        }
        
        // Convert JSON to irep and then to goto_functions
        json_irept json_converter(true);
        
        // Look for goto functions in the JSON structure
        // The exact structure depends on how CBMC outputs JSON goto functions
        const json_objectt &json_obj = to_json_object(json_result);
        
        // Clear existing goto functions
        goto_functions.function_map.clear();
        
        // Parse functions array from JSON
        if (json_obj.find("functions") != json_obj.end() && json_obj["functions"].is_array()) {
            const json_arrayt &functions_array = to_json_array(json_obj["functions"]);
            
            for (const auto &func_json : functions_array) {
                if (!func_json.is_object()) continue;
                
                const json_objectt &func_obj = to_json_object(func_json);
                
                // Get function name
                if (func_obj.find("name") == func_obj.end() || !func_obj["name"].is_string()) continue;
                std::string func_name = func_obj["name"].value;
                
                std::cout << "\n";
                std::cout << "Parsing function: " << func_name << std::endl;
                
                // Create goto_functiont
                goto_functiont goto_function;
                
                // Check if function has body available
                bool has_body = false;
                if (func_obj.find("isBodyAvailable") != func_obj.end() && func_obj["isBodyAvailable"].is_true()) {
                    has_body = true;
                }
                
                // Parse instructions if body is available
                if (has_body && func_obj.find("instructions") != func_obj.end() && func_obj["instructions"].is_array()) {
                    const json_arrayt &instructions_array = to_json_array(func_obj["instructions"]);
                    
                    for (const auto &instr_json : instructions_array) {
                        if (!instr_json.is_object()) continue;
                        
                        try {
                            const json_objectt &instr_obj = to_json_object(instr_json);
                        
                        // Parse instruction type and create instruction
                        goto_program_instruction_typet instr_type = OTHER;
                        std::string instr_id;
                        
                        try {
                            if (instr_obj.find("instructionId") != instr_obj.end() && instr_obj["instructionId"].is_string()) {
                                instr_id = instr_obj["instructionId"].value;                            
                            
                            // Map all 20 instruction types
                            if (instr_id == "NO_INSTRUCTION_TYPE") {
                                instr_type = NO_INSTRUCTION_TYPE;
                            } else if (instr_id == "GOTO") {
                                instr_type = GOTO;
                            } else if (instr_id == "ASSUME") {
                                instr_type = ASSUME;
                            } else if (instr_id == "ASSERT") {
                                instr_type = ASSERT;
                            } else if (instr_id == "OTHER") {
                                instr_type = OTHER;
                            } else if (instr_id == "SKIP") {
                                instr_type = SKIP;
                            } else if (instr_id == "START_THREAD") {
                                instr_type = START_THREAD;
                            } else if (instr_id == "END_THREAD") {
                                instr_type = END_THREAD;
                            } else if (instr_id == "LOCATION") {
                                instr_type = LOCATION;
                            } else if (instr_id == "END_FUNCTION") {
                                instr_type = END_FUNCTION;
                            } else if (instr_id == "ATOMIC_BEGIN") {
                                instr_type = ATOMIC_BEGIN;
                            } else if (instr_id == "ATOMIC_END") {
                                instr_type = ATOMIC_END;
                            } else if (instr_id == "SET_RETURN_VALUE") {
                                instr_type = SET_RETURN_VALUE;
                            } else if (instr_id == "ASSIGN") {
                                instr_type = ASSIGN;
                            } else if (instr_id == "DECL") {
                                instr_type = DECL;
                            } else if (instr_id == "DEAD") {
                                instr_type = DEAD;
                            } else if (instr_id == "FUNCTION_CALL") {
                                instr_type = FUNCTION_CALL;
                            } else if (instr_id == "THROW") {
                                instr_type = THROW;
                            } else if (instr_id == "CATCH") {
                                instr_type = CATCH;
                            } else if (instr_id == "INCOMPLETE_GOTO") {
                                instr_type = INCOMPLETE_GOTO;
                            } else {
                                // Default to OTHER for instruction types
                                instr_type = OTHER;
                                std::cout << "  Warning: OTHER instruction type: " << instr_id << std::endl;
                            }
                            } else {
                                std::cout << "  Warning: No instructionId found, using OTHER" << std::endl;
                                instr_id = "OTHER";
                                instr_type = OTHER;
                            }
                        } catch (const std::exception& e) {
                            std::cout << "  Error parsing instructionId: " << e.what() << ", using OTHER" << std::endl;
                            instr_id = "OTHER";
                            instr_type = OTHER;
                        }
                        
                        // Create goto_programt::instructiont with correct type
                        goto_programt::instructiont instruction(instr_type);
                        
                        // Parse instruction field if present (mainly for OTHER type instructions)
                        // if (instr_obj.find("instruction") != instr_obj.end() && instr_type == OTHER) {
                        //     try {
                        //         irept instr_irep = json_converter.convert_from_json(instr_obj["instruction"]);
                        //         goto_instruction_codet instr_code = static_cast<const goto_instruction_codet &>(instr_irep);
                        //         instruction.code_nonconst() = instr_code;
                        //         std::cout << "  Parsed instruction field for " << instr_id << std::endl;
                        //     } catch (const std::exception& e) {
                        //         std::cout << "  Warning: Failed to parse instruction field for " << instr_id << ": " << e.what() << std::endl;
                        //         // Continue without setting instruction code
                        //     }
                        // }
                        
                        // Parse operands if present
                        if (instr_obj.find("operands") != instr_obj.end() && instr_obj["operands"].is_array()) {
                            const json_arrayt &operands_array = to_json_array(instr_obj["operands"]);
                            
                            try {
                                // Convert array to vector for easier access
                                std::vector<jsont> operands_vec(operands_array.begin(), operands_array.end());
                                
                                // Parse operands for all instruction types that can have them
                                if (operands_vec.size() > 0) {
                                    if (instr_type == ASSIGN && operands_vec.size() >= 2) {
                                        // ASSIGN: operands[0] = lhs, operands[1] = rhs
                                        irept lhs_irep = json_converter.convert_from_json(operands_vec[0]);
                                        irept rhs_irep = json_converter.convert_from_json(operands_vec[1]);
                                        exprt lhs_expr = static_cast<const exprt &>(lhs_irep);
                                        exprt rhs_expr = static_cast<const exprt &>(rhs_irep);
                                        
                                        code_assignt assign_code(lhs_expr, rhs_expr);
                                        instruction.code_nonconst() = assign_code;
                                        
                                    } else if (instr_type == FUNCTION_CALL) {
                                        // FUNCTION_CALL: operands[0] = lhs (optional), operands[1] = function, operands[2+] = arguments
                                        // Format should be: CALL lhs := function(args)
                                        
                                        exprt func_expr;
                                        size_t arg_start_idx = 2;
                                        
                                        if (operands_vec.size() >= 2) {
                                            // operands[1] is the function
                                            irept func_irep = json_converter.convert_from_json(operands_vec[1]);
                                            func_expr = static_cast<const exprt &>(func_irep);
                                        } else if (operands_vec.size() >= 1) {
                                            // Only one operand, treat as function with no lhs
                                            irept func_irep = json_converter.convert_from_json(operands_vec[0]);
                                            func_expr = static_cast<const exprt &>(func_irep);
                                            arg_start_idx = 1;
                                        }
                                        
                                        code_function_callt call_code(func_expr);
                                        
                                        // Parse lhs if present (operands[0]) - only when we have 2+ operands
                                        if (operands_vec.size() >= 2 && !operands_vec[0].is_null()) {
                                            irept lhs_irep = json_converter.convert_from_json(operands_vec[0]);
                                            exprt lhs_expr = static_cast<const exprt &>(lhs_irep);
                                            call_code.lhs() = lhs_expr;
                                        }
                                        
                                        // Parse arguments starting from arg_start_idx
                                        for (size_t i = arg_start_idx; i < operands_vec.size(); ++i) {
                                            // Check if this is an empty arguments placeholder
                                            bool skip_operand = false;
                                            if (operands_vec[i].is_object()) {
                                                const json_objectt &arg_obj = to_json_object(operands_vec[i]);
                                                if (arg_obj.find("id") != arg_obj.end() && 
                                                    arg_obj["id"].is_string() && 
                                                    arg_obj["id"].value == "arguments") {
                                                    // Skip empty arguments placeholder
                                                    skip_operand = true;
                                                }
                                            }
                                            
                                            if (!skip_operand) {
                                                irept arg_irep = json_converter.convert_from_json(operands_vec[i]);
                                                exprt arg_expr = static_cast<const exprt &>(arg_irep);
                                                call_code.arguments().push_back(arg_expr);
                                            }
                                        }
                                        
                                        instruction.code_nonconst() = call_code;
                                        
                                    } else if (instr_type == SET_RETURN_VALUE) {
                                        // SET_RETURN_VALUE: operands[0] = return value
                                        irept ret_irep = json_converter.convert_from_json(operands_vec[0]);
                                        exprt ret_expr = static_cast<const exprt &>(ret_irep);
                                        
                                        code_returnt return_code(ret_expr);
                                        instruction.code_nonconst() = return_code;
                                        
                                    } else if (instr_type == ASSERT || instr_type == ASSUME) {
                                        // ASSERT/ASSUME: operands[0] = condition
                                        irept cond_irep = json_converter.convert_from_json(operands_vec[0]);
                                        exprt cond_expr = static_cast<const exprt &>(cond_irep);
                                        instruction.condition_nonconst() = cond_expr;
                                        
                                    } else if (instr_type == GOTO) {
                                        // GOTO can have up to 4 operands: condition, targets, labels, etc.
                                        // Parse condition (operands[0]) if present
                                        if (operands_vec.size() >= 1) {
                                            irept cond_irep = json_converter.convert_from_json(operands_vec[0]);
                                            exprt cond_expr = static_cast<const exprt &>(cond_irep);
                                            instruction.condition_nonconst() = cond_expr;
                                        }
                                        
                                        // Parse additional GOTO operands (targets, labels) as code if present
                                        if (operands_vec.size() >= 2) {
                                            // Parse remaining operands as generic code structure
                                            irept code_irep = json_converter.convert_from_json(operands_vec[1]);
                                            goto_instruction_codet code = static_cast<const goto_instruction_codet &>(code_irep);
                                            instruction.code_nonconst() = code;
                                        }
                                        
                                        std::cout << "  GOTO with " << operands_vec.size() << " operands" << std::endl;
                                        
                                    } else if (instr_type == THROW) {
                                        // THROW: operands[0] = exception list
                                        irept code_irep = json_converter.convert_from_json(operands_vec[0]);
                                        goto_instruction_codet code = static_cast<const goto_instruction_codet &>(code_irep);
                                        instruction.code_nonconst() = code;
                                        
                                    } else if (instr_type == CATCH) {
                                        // CATCH: operands[0] = exception list
                                        irept code_irep = json_converter.convert_from_json(operands_vec[0]);
                                        goto_instruction_codet code = static_cast<const goto_instruction_codet &>(code_irep);
                                        instruction.code_nonconst() = code;
                                        
                                    } else if (instr_type == DECL) {
                                        // DECL: operands[0] = symbol being declared
                                        irept symbol_irep = json_converter.convert_from_json(operands_vec[0]);
                                        exprt symbol_expr = static_cast<const exprt &>(symbol_irep);
                                        
                                        // Create a declaration code with the symbol
                                        goto_instruction_codet decl_code(ID_decl);
                                        decl_code.operands().push_back(symbol_expr);
                                        instruction.code_nonconst() = decl_code;
                                        
                                    } else if (instr_type == DEAD) {
                                        // DEAD: operands[0] = symbol going out of scope
                                        irept symbol_irep = json_converter.convert_from_json(operands_vec[0]);
                                        exprt symbol_expr = static_cast<const exprt &>(symbol_irep);
                                        
                                        // Create a dead code with the symbol
                                        goto_instruction_codet dead_code(ID_dead);
                                        dead_code.operands().push_back(symbol_expr);
                                        instruction.code_nonconst() = dead_code;
                                        
                                    } else if (instr_id == "INPUT") {
                                        // INPUT: create proper INPUT instruction
                                        // Parse operands as input variable assignments
                                        goto_instruction_codet input_code(ID_input);
                                        for (const auto& operand : operands_vec) {
                                            irept operand_irep = json_converter.convert_from_json(operand);
                                            exprt operand_expr = static_cast<const exprt &>(operand_irep);
                                            input_code.operands().push_back(operand_expr);
                                        }
                                        instruction.code_nonconst() = input_code;
                                        
                                    } else if (instr_type == OTHER) {
                                        // OTHER: parse operands as generic code with specific OTHER handling
                                        goto_instruction_codet other_code(ID_code);
                                        for (const auto& operand : operands_vec) {
                                            irept operand_irep = json_converter.convert_from_json(operand);
                                            exprt operand_expr = static_cast<const exprt &>(operand_irep);
                                            other_code.operands().push_back(operand_expr);
                                        }
                                        instruction.code_nonconst() = other_code;
                                        
                                    } else {
                                        // For remaining instruction types, parse as generic code
                                        irept code_irep = json_converter.convert_from_json(operands_vec[0]);
                                        goto_instruction_codet code = static_cast<const goto_instruction_codet &>(code_irep);
                                        instruction.code_nonconst() = code;
                                    }
                                }
                                
                            } catch (const std::exception& e) {
                                std::cout << "  Warning: Failed to parse operands for " << instr_id << ": " << e.what() << std::endl;
                            }
                        } else if (instr_obj.find("instruction") == instr_obj.end()) {
                            // No operands and no instruction field - instruction types like SKIP, LOCATION, END_FUNCTION, etc.
                            std::cout << "  No operands or instruction field for " << instr_id << std::endl;
                        }
                        
                        // Parse guard if present
                        if (instr_obj.find("guard") != instr_obj.end()) {
                            try {
                                irept guard_irep = json_converter.convert_from_json(instr_obj["guard"]);
                                exprt guard_expr = static_cast<const exprt &>(guard_irep);
                                instruction.condition_nonconst() = guard_expr;
                            } catch (const std::exception& e) {
                                std::cout << "Warning: Failed to parse guard: " << e.what() << std::endl;
                            }
                        }
                        
                        // Add instruction to function body
                        goto_function.body.add(std::move(instruction));
                        
                        } catch (const std::exception& e) {
                            std::cout << "  Error processing instruction: " << e.what() << ", skipping" << std::endl;
                            continue;
                        }
                    }
                }
                
                // Add function to map
                goto_functions.function_map[func_name] = std::move(goto_function);
            }
        }
        
        std::cout << "\nSuccessfully parsed " << goto_functions.function_map.size() 
                  << " goto functions from JSON" << std::endl;
        return true;
        
    } catch (const std::exception& e) {
        std::cout << "\nException parsing JSON goto functions: " << e.what() << std::endl;
        return false;
    }
}

int main() {
    // Create command line object
    cmdlinet cmdline;
    ui_message_handlert message_handler(cmdline, "write_goto_example");    

    // Read a goto binary from file: hard-coded to simple.gb
    std::string input_file = "simple.gb";
    std::optional<goto_modelt> maybe_model;
    goto_modelt orig_model;
    
    try {
        maybe_model = read_goto_binary(input_file, message_handler);
    } catch (const std::exception& e) {
        std::cout << "\nException reading goto binary: " << e.what() << std::endl;
        return 1;
    }

    if (maybe_model.has_value()) {
        auto my_model = std::move(*maybe_model);
        orig_model = std::move(my_model);
        std::cout << "\nSuccessfully read goto binary" << std::endl;    
        
        // show_goto_functions(my_model, message_handler, false);
        // show_symbol_table(my_model.symbol_table, message_handler);
        
        std::cout << "\n##############################################################################";

//        // Reconstruct goto-binary from `my_model`: hard-coded to write to program2.gb.
//        std::string output_file = "program2.gb";
//        bool failure = write_goto_binary(output_file, my_model, message_handler);
//            
//        if (failure) {
//            std::cout << "\nFailed to write goto binary to " << output_file << std::endl;
//            return 1;
//        } else {
//            std::cout << "\nSuccessfully wrote goto binary" << std::endl;
//        }

    } else {
        std::cout << "\nFailed to read goto binary from " << input_file << std::endl;
        return 1;
    }

    // Register languages to fix empty language registry
    register_language(new_ansi_c_language);
    register_language(new_json_symtab_language);

    symbol_tablet json_symbol_table;
    
    // Parse JSON symbol table: hard-coded to simple.symtab.json.
    try {        
        std::ifstream json_file("simple.symtab.json");
        if (json_file.is_open()) {
            json_symtab_languaget json_language;
            if (!json_language.parse(json_file, "simple.symtab.json", message_handler)) {
                if (!json_language.typecheck(json_symbol_table, "simple.symtab.json", message_handler)) {
                    std::cout << "\nSuccessfully parsed JSON symbol table" << std::endl;
                    show_symbol_table(json_symbol_table, message_handler);
                } else {
                    std::cout << "Failed to typecheck JSON symbol table" << std::endl;
                }
            } else {
                std::cout << "Failed to parse JSON symbol table" << std::endl;
            }
            json_file.close();
        } else {
            std::cout << "Could not open simple.symtab.json" << std::endl;
        }
    } catch (const std::exception& e) {
        std::cout << "Exception in JSON parsing: " << e.what() << std::endl;
    }

    std::cout << "\n##############################################################################";
    
    // Parse JSON goto functions: hard-coded to goto_functions.json.
    goto_functionst json_goto_functions;
    messaget msg(message_handler);
    // json_goto_functions = std::move(orig_model.goto_functions);
   if (parse_json_goto_functions("simple.goto_functions.json", json_goto_functions, message_handler)) {
       std::cout << "Successfully parsed JSON goto functions" << std::endl;

       // Copy __CPROVER_start from original model if it exists
       auto cprover_start_it = orig_model.goto_functions.function_map.find("__CPROVER__start");
       if (cprover_start_it != orig_model.goto_functions.function_map.end()) {
           std::cout << "Found __CPROVER__start in original model" << std::endl;
           cprover_start_it->second.body.output(msg.status());
           msg.status() << messaget::eom;
           goto_functiont copied_function;
           copied_function.copy_from(cprover_start_it->second);
           json_goto_functions.function_map["__CPROVER__start"] = std::move(copied_function);
           // json_goto_functions.function_map.emplace("__CPROVER__start", std::move(copied_function));
           std::cout << "Copied __CPROVER__start from original model" << std::endl;
       }

         const namespacet ns(json_symbol_table);
         show_goto_functions(ns, message_handler, json_goto_functions, false);
         std::cout << "Done with displaying GOTO functions" << std::endl;
   } else {
       std::cout << "Failed to parse JSON goto functions" << std::endl;
   }

    std::cout << "\n##############################################################################";
    
    // Reconstruct goto-binary from `json_goto_functions` and `json_symbol_table`
    std::string output_file = "simple.recons.gb";
    goto_modelt model;
    model.symbol_table = std::move(json_symbol_table);
    model.goto_functions = std::move(json_goto_functions);
    
    bool failure = write_goto_binary(output_file, model, message_handler);
    
    if (failure) {
        std::cout << "\nFailed to write goto binary to " << output_file << std::endl;
        return 1;
    } else {
        std::cout << "\nSuccessfully wrote reconstructed goto binary to " << output_file << std::endl;
    }
    return 0;
}