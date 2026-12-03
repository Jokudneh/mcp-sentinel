export { CallLoopBreaker, fingerprintToolCall } from './gate/backoff.js';
export {
  assertSafeRegexPattern,
  evaluateCustomRulesForLeaf,
  matchCustomRuleValue,
  UnsafeRegexError,
} from './gate/rules-custom.js';
export {
  ConfigError,
  DEFAULT_CONFIG,
  loadConfigFile,
  serializeDefaultConfig,
  validateConfig,
} from './gate/rules.js';
export { evaluateToolCall, evaluateToolResponse, matchesToolPattern } from './gate/validate.js';
export {
  redactSecretsInText,
  redactSecretsInValue,
  scanSecrets,
  shannonEntropy,
  type SecretMatch,
} from './gate/redact.js';
export {
  SEVERITY_RANK,
  compareSeverity,
  maxSeverity,
  type CustomRuleConfig,
  type CustomRuleDirection,
  type CustomRuleMatchType,
  type EnforcementMode,
  type EvaluationResult,
  type FindingCategory,
  type LoopProtectionConfig,
  type PolicyDecision,
  type RuleFinding,
  type SentinelConfig,
  type Severity,
} from './gate/types.js';
export {
  encodeFrame,
  MessageFramer,
  type FrameError,
  type FrameResult,
  type FramingMode,
  type ParsedFrame,
} from './shard/chunk-reader.js';
export {
  SENTINEL_BLOCKED_ERROR_CODE,
  createBlockedErrorResponse,
  extractToolCallParams,
  isJsonRpcNotification,
  isJsonRpcRequest,
  isJsonRpcResponse,
  type JsonRpcErrorResponse,
  type JsonRpcId,
  type JsonRpcMessage,
  type JsonRpcNotification,
  type JsonRpcRequest,
  type JsonRpcResponse,
  type McpToolCallParams,
} from './shard/record.js';
export { runStdioProxy, type McpProxyOptions } from './ingest/pipeline.js';
export { buildMarkdownReport, buildSarifReport, type SarifLog } from './ingest/report.js';
export {
  JsonlTracer,
  readTraceFile,
  summarizeTrace,
  type ToolStats,
  type TraceEvent,
  type TraceSummary,
} from './ingest/trace.js';
