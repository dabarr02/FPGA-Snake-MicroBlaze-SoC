----------------------------------------------------------------------------------
-- Company: 
-- Engineer: 
-- 
-- Create Date: 15.10.2025 13:01:52
-- Design Name: 
-- Module Name: contador - Behavioral
-- Project Name: 
-- Target Devices: 
-- Tool Versions: 
-- Description: 
-- 
-- Dependencies: 
-- 
-- Revision:
-- Revision 0.01 - File Created
-- Additional Comments:
-- 
----------------------------------------------------------------------------------


library IEEE;
use IEEE.std_logic_1164.all;
use IEEE.numeric_std.all;

entity contador is
    port (
        rst: in STD_LOGIC;
        clk: in STD_LOGIC;  -- Reloj del sistema 
        count_enable: in STD_LOGIC;  -- Señal de enable (conectar al clk_1Hz)
        contador_in: in STD_LOGIC_VECTOR(7 downto 0);
        contador_out: out STD_LOGIC_VECTOR(7 downto 0)
    );
end contador;

architecture contador_arch of contador is
    signal cuenta: unsigned(7 downto 0);
begin
    
    contador_out <= std_logic_vector(cuenta);
    
    process(rst, clk)
    begin
        if (rst = '0') then  -- Reset activo en bajo
            cuenta <= (others => '0');
        elsif (rising_edge(clk)) then
            if(count_enable = '1') then
                if (cuenta >= unsigned(contador_in)) then
                    cuenta <= (others => '0');  -- Resetear a 0 cuando llegue al valor máximo
                else
                    cuenta <= cuenta + 1;       -- Incrementar contador
                end if;
            end if;
            -- Si count_enable = '0', el contador mantiene su valor
        end if;
    end process;

end contador_arch;

