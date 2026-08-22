#ifndef STHS34PF80_REGS_H
#define STHS34PF80_REGS_H

/** \brief Mapa de registros del STHS34PF80. BASADO EN EL DATASHEET STHS34PF80 REV. 1.0 (2022-06-30)
 * y en el driver oficial de ST (STMicroelectronics) sths34pf80_func_cfg_write.c
 *
 * Direcciones tomadas de la Tabla 15 (página principal) y Tabla 16
 * @author STM
 **/

/*==================[inclusions]=============================================*/

/*==================[macros]=================================================*/

/* --- Página principal --- */
#define REG_WHO_AM_I        (0x0Fu)
#define REG_AVG_TRIM        (0x10u)
#define REG_CTRL0           (0x17u)
#define REG_CTRL1           (0x20u)
#define REG_CTRL2           (0x21u)
#define REG_CTRL3           (0x22u)
#define REG_STATUS          (0x23u)
#define REG_FUNC_STATUS     (0x25u)
#define REG_TPRESENCE_L     (0x3Au)  /* salida cruda (16-bit con signo), diagnostico */
#define REG_TPRESENCE_H     (0x3Bu)
#define REG_TMOTION_L       (0x3Cu)
#define REG_TMOTION_H       (0x3Du)

/* --- Acceso a página embebida --- */
#define REG_FUNC_CFG_ADDR   (0x08u)
#define REG_FUNC_CFG_DATA   (0x09u)
#define REG_PAGE_RW         (0x11u)

/* --- Página embebida (direcciones internas) --- */
#define EMB_PRESENCE_THS    (0x20u)  /* 0x20-0x21 */
#define EMB_MOTION_THS      (0x22u)  /* 0x22-0x23 */
#define EMB_ALGO_CONFIG     (0x28u)
#define EMB_RESET_ALGO      (0x2Au)

/* --- Bits CTRL2 (21h) --- */
#define CTRL2_BOOT            (1u << 7)
#define CTRL2_FUNC_CFG_ACCESS (1u << 4)
#define CTRL2_ONE_SHOT        (1u << 0)

/* --- Bits PAGE_RW (11h) --- */
#define PAGE_RW_FUNC_CFG_WRITE (1u << 6)
#define PAGE_RW_FUNC_CFG_READ  (1u << 5)

/* --- Bits ALGO_CONFIG (28h, pagina embebida) --- */
#define ALGO_CONFIG_SEL_ABS    (1u << 1)  /* comparacion en valor absoluto (AN5867) */
#define ALGO_CONFIG_COMP_TYPE  (1u << 2)  /* compensacion de temperatura ambiente (solo con CTRL0 gain mode default) */

/* --- Bits FUNC_STATUS (25h) --- */
#define FUNC_STATUS_PRES_FLAG       (1u << 2)
#define FUNC_STATUS_MOT_FLAG        (1u << 1)
#define FUNC_STATUS_TAMB_SHOCK_FLAG (1u << 0)

/* --- Bit STATUS (23h) --- */
#define STATUS_DRDY  (1u << 2)

/* --- Bits CTRL3 (22h): rutas INT --- */
#define CTRL3_IEN_INT_OR  (0x02u)  /* IEN[1:0]=10 -> INT_OR en pin INT */
#define CTRL3_INT_MSK_ALL (0x07u << 2) /* habilita pres+mot+shock en INT_OR */

/* --- AVG_TRIM (10h): AVG_TMOS=32 muestras (010b) -> ruido 25 LSBrms --- */
#define AVG_TRIM_TMOS_32  (0x02u)

#endif /* #ifndef STHS34PF80_REGS_H */

/*==================[end of file]============================================*/
